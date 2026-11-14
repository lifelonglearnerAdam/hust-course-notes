#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>
#include "linearpropagation.h"

struct LinearContext {
    int variables;
    int *mapping;          /*压缩列到原CNF变元号，条件原因仍用原编号。*/
    size_t words, count;
    uint64_t *original;
    uint64_t *basis;        /* 每行前words是残式和rhs，后words是条件来源位集。 */
    uint64_t *row;
    uint64_t *assigned, *true_bits, *nonroot;
    unsigned char *occupied, *emitted;
    int *conditions;
    clock_t start;
    double budget;
    unsigned work;
};

/* 功能：按机器字工作量定期检查CPU预算。
 * 输入：context有效，work=0强制检查。
 * 输出：超时或clock不可用为1；仅更新检查计数。 */
static int Expired(LinearContext *context, unsigned work)
{
    context->work += work;
    if (work && context->work < 4096u) return 0;
    context->work = 0;
    clock_t now = clock();
    return now == (clock_t)-1 ||
        (double)(now-context->start)*1000.0/CLOCKS_PER_SEC >= context->budget;
}

/* 功能：计算一个64位机器字的置位奇偶。
 * 输入：word任意；输出：0/1，不改变外部状态。 */
static unsigned WordParity(uint64_t word)
{
    word ^= word >> 32; word ^= word >> 16; word ^= word >> 8; word ^= word >> 4;
    return (unsigned)((UINT64_C(0x6996) >> (word & 15)) & 1);
}

/* 功能：定位非零机器字中的最低置位。
 * 输入：word非0；输出：0..63，无外部状态变化。 */
static unsigned LowBit(uint64_t word)
{
#if defined(__GNUC__) || defined(__clang__)
    return (unsigned)__builtin_ctzll(word);
#else
    unsigned bit = 0;
    while (!(word & 1)) { bit++; word >>= 1; }
    return bit;
#endif
}

/* 功能：读取残式中首个未知变元，排除右端位。
 * 输入：context有效，row为工作行或基行。
 * 输出：0..n-1，残式无变元时-1。 */
static int FirstCoefficient(const LinearContext *context, const uint64_t *row)
{
    for (size_t word = 0; word < context->words; word++) {
        uint64_t bits = row[word];
        if (word == (size_t)context->variables / 64)
            bits &= ~(UINT64_C(1) << (context->variables % 64));
        if (bits) return (int)(word*64 + LowBit(bits));
    }
    return -1;
}

/* 功能：将一条消元行的来源位集转换成可审查的CNF原因。
 * 输入：row的前半是残式/右端，后半是进入本次调用时的非根条件位集。
 * 输出：emit的返回值，0要求停止；当前value只用于确认条件的原真值。
 * 条件：来源按GF(2)异或跟随每次行运算，根事实无需条件文字。 */
static int EmitRow(LinearContext *context, const uint64_t *row, int variable,
                    LinearEmitter emit, void *user)
{
    int count = 0;
    for (size_t word = 0; word < context->words; word++) {
        uint64_t bits = row[context->words + word];
        while (bits) {
            int column = (int)(word*64 + LowBit(bits));
            int is_true = (int)((context->true_bits[word] >> (column%64)) & 1);
            int original = context->mapping[column];
            context->conditions[count++] = is_true ? -original : original;
            bits &= bits-1;
        }
    }
    int rhs = (int)((row[context->variables/64] >> (context->variables%64)) & 1);
    int conclusion = variable < 0 ? 0 : rhs ? context->mapping[variable] : -context->mapping[variable];
    return emit(user, conclusion, context->conditions, count);
}

/* 功能：释放上下文拥有的方程、列映射和工作缓冲。
 * 输入：context有效或NULL；输出：无返回值，释放后全部借用指针失效。 */
void DestroyLinearContext(LinearContext *context)
{
    if (!context) return;
    free(context->original); free(context->basis); free(context->row);
    free(context->assigned); free(context->true_bits); free(context->nonroot);
    free(context->occupied); free(context->emitted); free(context->conditions);
    free(context->mapping);
    free(context);
}

/* 功能：接管已证矩阵并建立条件消元工作区，初始列映射为原编号。
 * 输入：1<=n<=8192、独立行数count<=n、words覆盖n个变量位和一个rhs位。
 * 输出：上下文或NULL；成功失败均接管rows，工作矩阵超过32MiB安全跳过。 */
LinearContext *CreateLinearContext(int n, uint64_t *rows, size_t count, size_t words)
{
    if (n < 1 || n > 8192 || !rows || !count || count > (size_t)n || words != ((size_t)n+64)/64 ||
        (size_t)n > (32u*1024u*1024u)/(2*words*sizeof(uint64_t))) {
        free(rows); return NULL;
    }
    LinearContext *context = (LinearContext *)calloc(1, sizeof(LinearContext));
    if (!context) { free(rows); return NULL; }
    context->variables = n; context->count = count; context->words = words;
    context->original = rows;
    context->basis = (uint64_t *)calloc((size_t)n*2*words, sizeof(uint64_t));
    context->row = (uint64_t *)calloc(2*words, sizeof(uint64_t));
    context->assigned = (uint64_t *)calloc(words, sizeof(uint64_t));
    context->true_bits = (uint64_t *)calloc(words, sizeof(uint64_t));
    context->nonroot = (uint64_t *)calloc(words, sizeof(uint64_t));
    context->occupied = (unsigned char *)calloc((size_t)n, 1);
    context->emitted = (unsigned char *)calloc((size_t)n, 1);
    context->conditions = (int *)malloc((size_t)n*sizeof(int));
    context->mapping = (int *)malloc((size_t)n*sizeof(int));
    if (!context->basis || !context->row || !context->assigned || !context->true_bits ||
        !context->nonroot || !context->occupied || !context->emitted || !context->conditions || !context->mapping) {
        DestroyLinearContext(context); return NULL;
    }
    for (int column = 0; column < n; column++) context->mapping[column] = column+1;
    return context;
}

/* 功能：消去内部列，再将边界逻辑后果压缩为可重复传播的矩阵。
 * 输入：合法基础矩阵、原编号boundary及已证root、正有限CPU预算。
 * 输出：上下文或NULL；始终接管rows，超时/分配失败用未压缩的等价行回退。
 * 条件：投影只输出原方程的必要条件，不能据此宣称原CNF已经SAT。 */
LinearContext *CreateProjectedLinearContext(int n, uint64_t *rows, size_t count,
                                           size_t words, const int8_t *boundary,
                                           const int8_t *root, double budget_ms)
{
    if (!boundary || !root || !rows || !count || n < 1 || n > 8192 || count > (size_t)n ||
        words != ((size_t)n+64)/64 || !isfinite(budget_ms) || budget_ms <= 0)
        return CreateLinearContext(n, rows, count, words);
    clock_t start = clock();
    int *mapping = (int *)malloc((size_t)n*sizeof(int));
    unsigned char *used = (unsigned char *)calloc((size_t)n, 1);
    if (!mapping || !used) {
        free(mapping); free(used); return CreateLinearContext(n, rows, count, words);
    }
    size_t rank = 0;
    unsigned work = 0;
    for (int variable = 1; variable <= n; variable++) {
        if (boundary[variable] && root[variable] < 0) continue;
        size_t pivot = rank, word = (size_t)(variable-1)/64;
        uint64_t bit = UINT64_C(1) << ((variable-1)%64);
        while (pivot < count && !(rows[pivot*words+word] & bit)) pivot++;
        if (pivot == count) continue;
        for (size_t k = 0; k < words; k++) {
            uint64_t swap = rows[rank*words+k];
            rows[rank*words+k] = rows[pivot*words+k]; rows[pivot*words+k] = swap;
        }
        const uint64_t *source = rows+rank*words;
        for (size_t index = 0; index < count; index++) {
            if (index == rank || !(rows[index*words+word] & bit)) continue;
            for (size_t k = 0; k < words; k++) rows[index*words+k] ^= source[k];
            work += (unsigned)words;
            if (work >= 4096u) {
                work = 0;
                if (start == (clock_t)-1 || (double)(clock()-start)*1000.0/CLOCKS_PER_SEC >= budget_ms) {
                    free(mapping); free(used); return CreateLinearContext(n, rows, count, words);
                }
            }
        }
        rank++;
    }
    /* 仅未选作内部主元的行不含任何内部变元，它们是边界的必要条件。 */
    for (size_t index = rank; index < count; index++)
        for (size_t word = 0; word < words; word++) {
            uint64_t bits = rows[index*words+word];
            if (word == (size_t)n/64) bits &= ~(UINT64_C(1) << (n%64));
            while (bits) {
                used[word*64+LowBit(bits)] = 1; bits &= bits-1;
            }
        }
    int variables = 0;
    for (int column = 0; column < n; column++) {
        mapping[column] = used[column] ? variables++ : -1;
    }
    if (!variables || rank == count) { free(rows); free(mapping); free(used); return NULL; }
    size_t packed_words = ((size_t)variables+64)/64;
    uint64_t *packed = (uint64_t *)calloc((count-rank)*packed_words, sizeof(uint64_t));
    if (!packed) { free(mapping); free(used); return CreateLinearContext(n, rows, count, words); }
    for (size_t index = rank; index < count; index++) {
        uint64_t *target = packed+(index-rank)*packed_words;
        for (int column = 0; column < n; column++)
            if (mapping[column] >= 0 && ((rows[index*words+column/64] >> (column%64)) & 1))
                target[mapping[column]/64] |= UINT64_C(1) << (mapping[column]%64);
        if ((rows[index*words+n/64] >> (n%64)) & 1)
            target[variables/64] |= UINT64_C(1) << (variables%64);
    }
    /* 原矩阵行独立，因此投影保留行数不超过边界列数。 */
    LinearContext *context = CreateLinearContext(variables, packed, count-rank, packed_words);
    if (context)
        for (int column = 0; column < n; column++)
            if (mapping[column] >= 0) context->mapping[mapping[column]] = column+1;
    free(rows); free(mapping); free(used);
    return context;
}

/* 功能：用进入本次扫描时的赋值快照代入、消元，并发出严格条件原因。
 * 输入：上下文、原编号value/level、CPU预算与回调，满足头文件条件。
 * 输出：0完成、1回调/矛盾停止、-1预算停止；不作整个SAT问题判定。
 * 条件：原矩阵只读；残式和条件位集同时异或；回调不得回溯旧赋值。 */
int ScanLinearConsequences(LinearContext *context, const int8_t *value, const int *level,
                           double budget_ms, LinearEmitter emit, void *user)
{
    if (!context || !value || !level || !emit || !isfinite(budget_ms) || budget_ms <= 0) return -1;
    context->start = clock(); context->budget = budget_ms; context->work = 0;
    if (context->start == (clock_t)-1) return -1;
    size_t words = context->words, stride = 2*words;
    memset(context->occupied, 0, (size_t)context->variables);
    memset(context->emitted, 0, (size_t)context->variables);
    memset(context->assigned, 0, words*sizeof(uint64_t));
    memset(context->true_bits, 0, words*sizeof(uint64_t));
    memset(context->nonroot, 0, words*sizeof(uint64_t));
    for (int column = 0; column < context->variables; column++) {
        int original = context->mapping[column];
        if (value[original] < 0) continue;
        uint64_t bit = UINT64_C(1) << (column%64);
        context->assigned[column/64] |= bit;
        if (value[original]) context->true_bits[column/64] |= bit;
        if (level[original] > 0) context->nonroot[column/64] |= bit;
    }
    for (size_t index = 0; index < context->count; index++) {
        const uint64_t *source = context->original + index*words;
        uint64_t *row = context->row;
        int rhs = (int)((source[context->variables/64] >> (context->variables%64)) & 1);
        for (size_t word = 0; word < words; word++) {
            uint64_t bits = source[word];
            if (word == (size_t)context->variables/64)
                bits &= ~(UINT64_C(1) << (context->variables%64));
            row[word] = bits & ~context->assigned[word];
            row[words+word] = bits & context->nonroot[word];
            rhs ^= (int)WordParity(bits & context->true_bits[word]);
        }
        if (rhs) row[context->variables/64] |= UINT64_C(1) << (context->variables%64);
        for (;;) {
            int pivot = FirstCoefficient(context, row);
            if (pivot < 0) {
                if ((row[context->variables/64] >> (context->variables%64)) & 1) {
                    EmitRow(context, row, -1, emit, user); return 1;
                }
                break;
            }
            uint64_t *basis = context->basis + (size_t)pivot*stride;
            if (!context->occupied[pivot]) {
                memcpy(basis, row, stride*sizeof(uint64_t));
                context->occupied[pivot] = 1; break;
            }
            for (size_t word = 0; word < stride; word++) row[word] ^= basis[word];
            if (Expired(context, (unsigned)stride)) return -1;
        }
        if (Expired(context, (unsigned)stride)) return -1;
    }
    /* 反向清除主元时，条件来源必须和残式做同样的异或运算。 */
    for (int pivot = context->variables-1; pivot >= 0; pivot--) {
        if (!context->occupied[pivot]) continue;
        const uint64_t *source = context->basis + (size_t)pivot*stride;
        for (int lower = 0; lower < pivot; lower++) {
            if (Expired(context, 1)) return -1;
            if (!context->occupied[lower]) continue;
            uint64_t *row = context->basis + (size_t)lower*stride;
            if (!((row[pivot/64] >> (pivot%64)) & 1)) continue;
            for (size_t word = 0; word < stride; word++) row[word] ^= source[word];
            if (Expired(context, (unsigned)stride)) return -1;
        }
        int unit = 1;
        for (size_t word = 0; word < words; word++) {
            uint64_t bits = source[word];
            if (word == (size_t)context->variables/64)
                bits &= ~(UINT64_C(1) << (context->variables%64));
            uint64_t expected = word == (size_t)pivot/64 ? UINT64_C(1) << (pivot%64) : 0;
            if (bits != expected) { unit = 0; break; }
        }
        if (unit && !context->emitted[pivot]) {
            context->emitted[pivot] = 1;
            if (!EmitRow(context, source, pivot, emit, user)) return 1;
        }
    }
    return Expired(context, 0) ? -1 : 0;
}
