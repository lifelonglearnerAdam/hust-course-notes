#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>
#include <stddef.h>
#include "xorpreprocess.h"

#define XOR_MAX_VARIABLES 8192
#define XOR_MEMORY_LIMIT ((size_t)16 * 1024 * 1024)
#define XOR_CLOCK_INTERVAL 1024u

typedef struct {
    clock_t start;
    double milliseconds;
    unsigned work;
} Budget;

/* patterns的第m位记录禁止赋值m，负文字的位置就是该赋值中的1。
 * length=0为散列表空槽；重复原子句不增加模式的数量。 */
typedef struct {
    uint64_t patterns;
    uint16_t variables[6];
    unsigned char length;
} XorGroup;

typedef struct {
    XorGroup *groups;
    size_t capacity, used;
    uint64_t parity_patterns[7][2];
    unsigned char *unit_modes; /* bit0强制0，bit1强制1；可同时出现以检测矛盾。 */
} GroupTable;

typedef struct {
    uint64_t *basis, *row;
    unsigned char *occupied;
    size_t words;
    int variables;
} LinearSystem;

/* 功能：按工作量定期检查CPU预算，work=0强制检查。
 * 输入：budget有效，work为本次处理的循环/机器字数量。
 * 输出：达到预算或clock不可用为1，否则0；更新检查计数。 */
static int BudgetExpired(Budget *budget, unsigned work)
{
    budget->work += work;
    if (work && budget->work < XOR_CLOCK_INTERVAL) return 0;
    budget->work = 0;
    clock_t now = clock();
    return now == (clock_t)-1 ||
        (double)(now - budget->start) * 1000.0 / CLOCKS_PER_SEC >= budget->milliseconds;
}

/* 功能：计算64位字的奇偶校验位。
 * 输入：word为任意uint64_t。
 * 输出：置位数模2；不修改外部状态。 */
static unsigned Parity64(uint64_t word)
{
    word ^= word >> 32;
    word ^= word >> 16;
    word ^= word >> 8;
    word ^= word >> 4;
    return (unsigned)((UINT64_C(0x6996) >> (word & 15)) & 1);
}

/* 功能：归一化子句的同号重复文字，并按变元排序。
 * 输入：clause有效，n为变元上限；输出数组各可存6项。
 * 输出：1..6为唯一变元数，0表示空/重言/大于6而跳过，-1表示超时
 *       或非法文字；成功写variables及负文字mask，不修改原子句。 */
static int NormalizeClause(const ClauseNode *clause, int n, uint16_t variables[6],
                           unsigned *mask, Budget *budget)
{
    int literals[6], length = 0;
    for (const LiteralNode *node = clause->head; node; node = node->next) {
        if (BudgetExpired(budget, 1)) return -1;
        int literal = node->literal;
        if (!literal || literal < -n || literal > n) return -1;
        int variable = literal > 0 ? literal : -literal;
        int position = 0;
        while (position < length && abs(literals[position]) < variable) position++;
        if (position < length && abs(literals[position]) == variable) {
            if (literals[position] != literal) return 0;
            continue;
        }
        if (length == 6) return 0;
        for (int j = length; j > position; j--) literals[j] = literals[j - 1];
        literals[position] = literal;
        length++;
    }
    *mask = 0;
    for (int i = 0; i < length; i++) {
        variables[i] = (uint16_t)abs(literals[i]);
        if (literals[i] < 0) *mask |= 1u << i;
    }
    return length;
}

/* 功能：散列已排序的变元集合。
 * 输入：variables含length个变元，length取2..6。
 * 输出：32位散列值，仅用于查找；集合相等仍逐项比较。 */
static uint32_t GroupHash(const uint16_t *variables, int length)
{
    uint32_t hash = UINT32_C(2166136261);
    hash = (hash ^ (uint32_t)length) * UINT32_C(16777619);
    for (int i = 0; i < length; i++)
        hash = (hash ^ variables[i]) * UINT32_C(16777619);
    return hash;
}

/* 功能：扩展散列表并重新安置已有组。
 * 输入：table有效，capacity为0或2的幂；budget为CPU预算。
 * 输出：成功1，分配/预算/16MiB散列表限制失败0；失败保留旧表。
 * 条件：成功释放旧表，新表归table所有。 */
static int GrowGroups(GroupTable *table, Budget *budget)
{
    size_t capacity = table->capacity ? table->capacity * 2 : 64;
    if (capacity > XOR_MEMORY_LIMIT / sizeof(XorGroup)) return 0;
    XorGroup *groups = (XorGroup *)calloc(capacity, sizeof(XorGroup));
    if (!groups) return 0;
    for (size_t i = 0; i < table->capacity; i++) {
        if (BudgetExpired(budget, 1)) { free(groups); return 0; }
        if (!table->groups[i].length) continue;
        XorGroup group = table->groups[i];
        size_t position = GroupHash(group.variables, group.length) & (capacity - 1);
        while (groups[position].length) {
            if (BudgetExpired(budget, 1)) { free(groups); return 0; }
            position = (position + 1) & (capacity - 1);
        }
        groups[position] = group;
    }
    free(table->groups);
    table->groups = groups;
    table->capacity = capacity;
    return 1;
}

/* 功能：查找或新增一个相同变元集合的组。
 * 输入：table有效，variables按序且互异，length取2..6。
 * 输出：借用的组指针，资源或预算失败NULL；不接管输入数组。 */
static XorGroup *FindGroup(GroupTable *table, const uint16_t *variables,
                           int length, Budget *budget)
{
    if (!table->capacity || table->used >= table->capacity / 2)
        if (!GrowGroups(table, budget)) return NULL;
    size_t position = GroupHash(variables, length) & (table->capacity - 1);
    while (table->groups[position].length) {
        if (BudgetExpired(budget, 1)) return NULL;
        XorGroup *group = &table->groups[position];
        if (group->length == length &&
            !memcmp(group->variables, variables, (size_t)length * sizeof(uint16_t))) return group;
        position = (position + 1) & (table->capacity - 1);
    }
    XorGroup *group = &table->groups[position];
    memcpy(group->variables, variables, (size_t)length * sizeof(uint16_t));
    group->length = (unsigned char)length;
    table->used++;
    return group;
}

/* 功能：收集原CNF中的符号模式和归一化单位事实。
 * 输入：f合法只读，table初始全零，budget有效。
 * 输出：成功1，否则0；已分配的表/单位数组由调用者释放。
 * 条件：每个模式只记一次，未移除或改写任何原CNF。 */
static int CollectGroups(const Formula *f, GroupTable *table, Budget *budget)
{
    table->unit_modes = (unsigned char *)calloc((size_t)f->varCount + 1, 1);
    if (!table->unit_modes) return 0;
    for (int length = 2; length <= 6; length++)
        for (unsigned mask = 0; mask < (1u << length); mask++)
            table->parity_patterns[length][Parity64(mask)] |= UINT64_C(1) << mask;
    for (const ClauseNode *clause = f->head; clause; clause = clause->next) {
        if (BudgetExpired(budget, 1)) return 0;
        uint16_t variables[6];
        unsigned mask;
        int length = NormalizeClause(clause, f->varCount, variables, &mask, budget);
        if (length < 0) return 0;
        if (length == 1) {
            table->unit_modes[variables[0]] |= (unsigned char)(1u << (mask ? 0 : 1));
        } else if (length >= 2) {
            XorGroup *group = FindGroup(table, variables, length, budget);
            if (!group) return 0;
            group->patterns |= UINT64_C(1) << mask;
        }
    }
    return !BudgetExpired(budget, 0);
}

/* 功能：只识别完整单侧奇偶模式组，返回其XOR右端。
 * 输入：group为2..6变元组，table含各长度的全部奇偶模式掩码。
 * 输出：XOR右端0/1，缺模式或出现异侧模式时-1。
 * 条件：子句禁止的赋值奇偶为p时，允许赋值满足XOR=1-p。 */
static int GroupRightHandSide(const XorGroup *group, const GroupTable *table)
{
    if (group->patterns == table->parity_patterns[group->length][0]) return 1;
    if (group->patterns == table->parity_patterns[group->length][1]) return 0;
    return -1;
}

/* 功能：分配按主元列索引的GF(2)基及一条工作行。
 * 输入：system初始全零，1<=n<=8192。
 * 输出：成功1，分配或16MiB矩阵限制失败0；部分分配也由调用者释放。 */
static int InitSystem(LinearSystem *system, int n)
{
    system->variables = n;
    system->words = ((size_t)n + 1 + 63) / 64; /* 最后一位为右端项。 */
    size_t row_bytes = system->words * sizeof(uint64_t);
    if ((size_t)n + 1 > XOR_MEMORY_LIMIT / row_bytes) return 0;
    system->basis = (uint64_t *)calloc((size_t)n, row_bytes);
    system->row = (uint64_t *)calloc(system->words, sizeof(uint64_t));
    system->occupied = (unsigned char *)calloc((size_t)n, 1);
    return system->basis && system->row && system->occupied;
}

/* 功能：返回非零64位字中最低置位的位置。
 * 输入：word非零。
 * 输出：0..63；GCC使用内建指令，其它C99实现用移位回退。 */
static unsigned LowestBit(uint64_t word)
{
#if defined(__GNUC__) || defined(__clang__)
    return (unsigned)__builtin_ctzll(word);
#else
    unsigned bit = 0;
    while (!(word & 1)) { word >>= 1; bit++; }
    return bit;
#endif
}

/* 功能：寻找工作行中的首个变元系数，不把右端项当作变元。
 * 输入：system有效，row含n个变元位及一个右端位，其余位为0。
 * 输出：变元列0..n-1，无变元系数时-1。 */
static int FirstVariable(const LinearSystem *system, const uint64_t *row)
{
    for (size_t word = 0; word < system->words; word++) {
        uint64_t bits = row[word];
        if (word == (size_t)system->variables / 64)
            bits &= ~(UINT64_C(1) << (system->variables % 64));
        if (bits) return (int)(word * 64 + LowestBit(bits));
    }
    return -1;
}

/* 功能：向三角GF(2)基中插入工作行，以已有主元消元。
 * 输入：system->row为候选方程，budget有效。
 * 输出：0一致（可新增主元），1得到0=1，-1达到预算。
 * 条件：所有操作为整行异或，basis各行首个系数为其索引列。 */
static int InsertRow(LinearSystem *system, Budget *budget)
{
    for (;;) {
        if (BudgetExpired(budget, 1)) return -1;
        int pivot = FirstVariable(system, system->row);
        if (pivot < 0)
            return (int)((system->row[system->variables / 64] >>
                          (system->variables % 64)) & 1);
        uint64_t *basis = system->basis + (size_t)pivot * system->words;
        if (!system->occupied[pivot]) {
            memcpy(basis, system->row, system->words * sizeof(uint64_t));
            system->occupied[pivot] = 1;
            return BudgetExpired(budget, (unsigned)system->words) ? -1 : 0;
        }
        for (size_t word = (size_t)pivot / 64; word < system->words; word++)
            system->row[word] ^= basis[word];
        if (BudgetExpired(budget, (unsigned)system->words)) return -1;
    }
}

/* 功能：插入一个变元的单位方程。
 * 输入：system有效，variable取1..n，value为0/1。
 * 输出：同InsertRow；仅修改内部矩阵。 */
static int InsertUnit(LinearSystem *system, int variable, int value, Budget *budget)
{
    memset(system->row, 0, system->words * sizeof(uint64_t));
    system->row[(variable - 1) / 64] |= UINT64_C(1) << ((variable - 1) % 64);
    if (value) system->row[system->variables / 64] |= UINT64_C(1) << (system->variables % 64);
    return InsertRow(system, budget);
}

/* 功能：将已严格识别的XOR、原单位及已证根事实插入矩阵。
 * 输入：table/system有效，root_value为1..n的-1/0/1事实。
 * 输出：0一致，1线性矛盾，-1超时；不修改外部数组及CNF。 */
static int BuildSystem(const GroupTable *table, LinearSystem *system,
                       const int8_t *root_value, Budget *budget)
{
    for (size_t i = 0; i < table->capacity; i++) {
        if (BudgetExpired(budget, 1)) return -1;
        const XorGroup *group = &table->groups[i];
        if (!group->length) continue;
        int rhs = GroupRightHandSide(group, table);
        if (rhs < 0) continue;
        memset(system->row, 0, system->words * sizeof(uint64_t));
        for (int j = 0; j < group->length; j++) {
            int column = group->variables[j] - 1;
            system->row[column / 64] |= UINT64_C(1) << (column % 64);
        }
        if (rhs) system->row[system->variables / 64] |= UINT64_C(1) << (system->variables % 64);
        int result = InsertRow(system, budget);
        if (result) return result;
    }
    for (int variable = 1; variable <= system->variables; variable++) {
        for (int value = 0; value <= 1; value++)
            if (table->unit_modes[variable] & (1u << value)) {
                int result = InsertUnit(system, variable, value, budget);
                if (result) return result;
            }
        if (root_value[variable] != -1) {
            int result = InsertUnit(system, variable, root_value[variable], budget);
            if (result) return result;
        }
    }
    return 0;
}

/* 功能：由三角基反向消元，清除其它行中的主元得到RREF。
 * 输入：system为一致三角基，budget有效。
 * 输出：成功1，超时0；不改变外部输出，循环定期检查预算。 */
static int ReduceToRref(LinearSystem *system, Budget *budget)
{
    for (int pivot = system->variables - 1; pivot >= 0; pivot--) {
        if (!system->occupied[pivot]) continue;
        const uint64_t *source = system->basis + (size_t)pivot * system->words;
        for (int lower = 0; lower < pivot; lower++) {
            if (BudgetExpired(budget, 1)) return 0;
            if (!system->occupied[lower]) continue;
            uint64_t *row = system->basis + (size_t)lower * system->words;
            if (!((row[pivot / 64] >> (pivot % 64)) & 1)) continue;
            for (size_t word = (size_t)pivot / 64; word < system->words; word++)
                row[word] ^= source[word];
            if (BudgetExpired(budget, (unsigned)system->words)) return 0;
        }
    }
    return !BudgetExpired(budget, 0);
}

/* 功能：由RREF生成单变量事实和一个线性一致赋值。
 * 输入：system为一致RREF；phase给自由变量的初始极性。
 * 输出：成功1，超时/分配失败0；只写调用者提供的临时输出缓冲。
 * 条件：只含主元一个变元的行才产生implied，非主元自由变量不宣称必然。 */
static int MakeCandidate(const LinearSystem *system, const int8_t *phase,
                         int8_t *candidate, int8_t *facts, Budget *budget)
{
    uint64_t *free_bits = (uint64_t *)calloc(system->words, sizeof(uint64_t));
    if (!free_bits) return 0;
    for (int variable = 0; variable < system->variables; variable++) {
        candidate[variable + 1] = phase[variable + 1] == 0 ? 0 : 1;
        if (!system->occupied[variable] && candidate[variable + 1])
            free_bits[variable / 64] |= UINT64_C(1) << (variable % 64);
    }
    int success = 1;
    for (int pivot = 0; pivot < system->variables; pivot++) {
        if (!system->occupied[pivot]) continue;
        const uint64_t *row = system->basis + (size_t)pivot * system->words;
        int rhs = (int)((row[system->variables / 64] >> (system->variables % 64)) & 1);
        int value = rhs, unit = 1;
        for (size_t word = 0; word < system->words; word++) {
            value ^= (int)Parity64(row[word] & free_bits[word]);
            uint64_t variables = row[word];
            if (word == (size_t)system->variables / 64)
                variables &= ~(UINT64_C(1) << (system->variables % 64));
            uint64_t expected = word == (size_t)pivot / 64 ? UINT64_C(1) << (pivot % 64) : 0;
            if (variables != expected) unit = 0;
        }
        candidate[pivot + 1] = (int8_t)value;
        if (unit) facts[pivot + 1] = (int8_t)rhs;
        if (BudgetExpired(budget, (unsigned)system->words)) { success = 0; break; }
    }
    free(free_bits);
    return success;
}

/* 功能：提交前把候选赋值代回每个识别XOR、原单位和根事实。
 * 输入：table有效，candidate含1..n的0/1赋值。
 * 输出：全部满足且预算未超为1，否则0；不修改候选。 */
static int ValidateCandidate(const GroupTable *table, int n, const int8_t *root_value,
                             const int8_t *candidate, Budget *budget)
{
    for (size_t i = 0; i < table->capacity; i++) {
        if (BudgetExpired(budget, 1)) return 0;
        const XorGroup *group = &table->groups[i];
        if (!group->length) continue;
        int rhs = GroupRightHandSide(group, table);
        if (rhs < 0) continue;
        int parity = 0;
        for (int j = 0; j < group->length; j++) parity ^= candidate[group->variables[j]];
        if (parity != rhs) return 0;
    }
    for (int variable = 1; variable <= n; variable++) {
        if (candidate[variable] != 0 && candidate[variable] != 1) return 0;
        if ((root_value[variable] != -1 && candidate[variable] != root_value[variable]) ||
            (table->unit_modes[variable] & (1u << (1 - candidate[variable])))) return 0;
        if (BudgetExpired(budget, 1)) return 0;
    }
    return !BudgetExpired(budget, 0);
}

/* 功能：从一致RREF中收集恰含两个变元的行。
 * 输入：system为一致RREF，relations/count为非空输出，budget有效。
 * 输出：成功1并交付关系数组及数量，超时/分配失败0。
 * 条件：数组最多n项，调用者接管成功返回数组并free；没有关系时NULL。 */
static int CollectBinaryRelations(const LinearSystem *system, XorBinary **relations,
                                  size_t *count, Budget *budget)
{
    XorBinary *result = (XorBinary *)malloc((size_t)system->variables * sizeof(XorBinary));
    if (!result) return 0;
    size_t used = 0;
    for (int pivot = 0; pivot < system->variables; pivot++) {
        if (!system->occupied[pivot]) continue;
        const uint64_t *row = system->basis + (size_t)pivot * system->words;
        int variables[2], coefficients = 0;
        for (size_t word = 0; word < system->words && coefficients <= 2; word++) {
            uint64_t bits = row[word];
            if (word == (size_t)system->variables / 64)
                bits &= ~(UINT64_C(1) << (system->variables % 64));
            while (bits && coefficients <= 2) {
                if (coefficients < 2) variables[coefficients] = (int)(word * 64 + LowestBit(bits) + 1);
                coefficients++;
                bits &= bits - 1;
            }
        }
        if (coefficients == 2) {
            result[used].first = variables[0];
            result[used].second = variables[1];
            result[used].parity = (int8_t)((row[system->variables / 64] >>
                                           (system->variables % 64)) & 1);
            used++;
        }
        if (BudgetExpired(budget, (unsigned)system->words)) { free(result); return 0; }
    }
    if (!used) { free(result); result = NULL; }
    *relations = result;
    *count = used;
    return !BudgetExpired(budget, 0);
}

/* 功能：从一致RREF收集恰含2..6个变元的短行。
 * 输入：system为一致RREF，rows/count为非空输出，budget有效。
 * 输出：成功1并交付数组，超时/分配失败0；无短行时NULL/0。
 * 条件：变量按升序写出，每行最多6项；成功数组由调用者free。 */
static int CollectShortRelations(const LinearSystem *system, XorShort **rows,
                                 size_t *count, Budget *budget)
{
    XorShort *result = (XorShort *)malloc((size_t)system->variables * sizeof(XorShort));
    if (!result) return 0;
    size_t used = 0;
    for (int pivot = 0; pivot < system->variables; pivot++) {
        if (!system->occupied[pivot]) continue;
        const uint64_t *row = system->basis + (size_t)pivot * system->words;
        int variables[6], coefficients = 0;
        for (size_t word = 0; word < system->words && coefficients <= 6; word++) {
            uint64_t bits = row[word];
            if (word == (size_t)system->variables / 64)
                bits &= ~(UINT64_C(1) << (system->variables % 64));
            while (bits && coefficients <= 6) {
                if (coefficients < 6) variables[coefficients] = (int)(word * 64 + LowestBit(bits) + 1);
                coefficients++;
                bits &= bits - 1;
            }
        }
        if (coefficients >= 2 && coefficients <= 6) {
            memset(&result[used], 0, sizeof(XorShort));
            memcpy(result[used].variables, variables, (size_t)coefficients * sizeof(int));
            result[used].length = (int8_t)coefficients;
            result[used].parity = (int8_t)((row[system->variables / 64] >>
                                           (system->variables % 64)) & 1);
            used++;
        }
        if (BudgetExpired(budget, (unsigned)system->words)) { free(result); return 0; }
    }
    if (!used) { free(result); result = NULL; }
    *rows = result;
    *count = used;
    return !BudgetExpired(budget, 0);
}

/* 功能：按主元列升序复制一致RREF有效行至连续矩阵。
 * 输入：system为一致RREF，rows/count为非空输出，budget有效。
 * 输出：成功1并交付rank*words个uint64_t，超时/分配失败0。
 * 条件：不改变system，数组由调用者free，矩阵本身不超过16MiB。 */
static int CopyRrefMatrix(const LinearSystem *system, uint64_t **rows,
                          size_t *count, Budget *budget)
{
    size_t rank = 0;
    for (int pivot = 0; pivot < system->variables; pivot++)
        if (system->occupied[pivot]) rank++;
    if (rank > XOR_MEMORY_LIMIT / (system->words * sizeof(uint64_t))) return 0;
    uint64_t *matrix = rank ? (uint64_t *)malloc(rank * system->words * sizeof(uint64_t)) : NULL;
    if (rank && !matrix) return 0;
    size_t copied = 0;
    for (int pivot = 0; pivot < system->variables; pivot++) {
        if (system->occupied[pivot]) {
            memcpy(matrix + copied * system->words,
                   system->basis + (size_t)pivot * system->words,
                   system->words * sizeof(uint64_t));
            copied++;
        }
        if (BudgetExpired(budget, (unsigned)system->words)) { free(matrix); return 0; }
    }
    *rows = matrix;
    *count = rank;
    return !BudgetExpired(budget, 0);
}

/* 功能：共享提取、消元和原子提交流程，关系输出可同时为NULL以省略收集。
 * 输入：公开接口契约同头文件；每种关系输出对要么均非空，要么均NULL。
 * 输出：1矛盾、0一致、-1跳过/失败；失败不提交事实、相位或关系。
 * 条件：所有逻辑后果只来自完整XOR组/单位/已证根事实，内部资源释放。 */
static int Preprocess(const Formula *f, const int8_t *root_value,
                      int8_t *phase, int8_t *implied, XorBinary **relations,
                      size_t *relation_count, XorShort **short_rows,
                      size_t *short_count, uint64_t **matrix_rows,
                      size_t *matrix_count, size_t *matrix_words, double budget_ms)
{
    if (!f || !implied || f->varCount < 0) return -1;
    for (int variable = 0; variable <= f->varCount; variable++) implied[variable] = -1;
    if (!root_value || !phase || f->varCount < 1 || f->varCount > XOR_MAX_VARIABLES ||
        !isfinite(budget_ms) || budget_ms <= 0.0) return -1;
    Budget budget = {clock(), budget_ms, 0};
    if (budget.start == (clock_t)-1) return -1;
    for (int variable = 1; variable <= f->varCount; variable++)
        if (root_value[variable] < -1 || root_value[variable] > 1) return -1;

    GroupTable table;
    LinearSystem system;
    memset(&table, 0, sizeof(table));
    memset(&system, 0, sizeof(system));
    int8_t *candidate = NULL, *facts = NULL;
    XorBinary *binary = NULL;
    size_t binary_count = 0;
    XorShort *short_result = NULL;
    size_t short_size = 0;
    uint64_t *matrix_result = NULL;
    size_t matrix_size = 0;
    int result = -1, nontrivial = 0;
    if (!CollectGroups(f, &table, &budget)) goto cleanup;
    for (size_t i = 0; i < table.capacity; i++) {
        if (BudgetExpired(&budget, 1)) goto cleanup;
        if (table.groups[i].length && GroupRightHandSide(&table.groups[i], &table) >= 0) {
            nontrivial = 1;
            break;
        }
    }
    if (!nontrivial || !InitSystem(&system, f->varCount)) goto cleanup;
    int elimination = BuildSystem(&table, &system, root_value, &budget);
    if (elimination == 1) { result = 1; goto cleanup; }
    if (elimination < 0 || !ReduceToRref(&system, &budget)) goto cleanup;
    candidate = (int8_t *)malloc((size_t)f->varCount + 1);
    facts = (int8_t *)malloc((size_t)f->varCount + 1);
    if (!candidate || !facts) goto cleanup;
    memset(facts, -1, (size_t)f->varCount + 1);
    if (!MakeCandidate(&system, phase, candidate, facts, &budget) ||
        !ValidateCandidate(&table, f->varCount, root_value, candidate, &budget)) goto cleanup;
    if (relations && !CollectBinaryRelations(&system, &binary, &binary_count, &budget)) goto cleanup;
    if (short_rows && !CollectShortRelations(&system, &short_result, &short_size, &budget)) goto cleanup;
    if (matrix_rows && !CopyRrefMatrix(&system, &matrix_result, &matrix_size, &budget)) goto cleanup;
    if (BudgetExpired(&budget, 0)) goto cleanup;
    memcpy(implied, facts, (size_t)f->varCount + 1);
    memcpy(phase + 1, candidate + 1, (size_t)f->varCount);
    if (relations) {
        *relations = binary;
        *relation_count = binary_count;
        binary = NULL;
    }
    if (short_rows) {
        *short_rows = short_result;
        *short_count = short_size;
        short_result = NULL;
    }
    if (matrix_rows) {
        *matrix_rows = matrix_result;
        *matrix_count = matrix_size;
        *matrix_words = system.words;
        matrix_result = NULL;
    }
    result = 0;

cleanup:
    free(matrix_result);
    free(short_result);
    free(binary);
    free(candidate);
    free(facts);
    free(system.basis);
    free(system.row);
    free(system.occupied);
    free(table.groups);
    free(table.unit_modes);
    return result;
}

/* 功能：执行不输出二元关系的受限XOR预处理。
 * 输入：公式及数组/预算条件同头文件，f只读且数组互不重叠。
 * 输出：1矛盾、0成功提交、-1跳过或失败；内部资源释放。 */
int XorPreprocess(const Formula *f, const int8_t *root_value,
                  int8_t *phase, int8_t *implied, double budget_ms)
{
    return Preprocess(f, root_value, phase, implied, NULL, NULL, NULL, NULL, NULL, NULL, NULL, budget_ms);
}

/* 功能：受限XOR预处理并输出消元证明的二元逻辑后果。
 * 输入：条件同头文件；relations及relation_count非空，输出所有权交调用者。
 * 输出：1矛盾、0成功、-1跳过/失败；非0时关系NULL/0且事实不提交。 */
int XorPreprocessRelations(const Formula *f, const int8_t *root_value,
                           int8_t *phase, int8_t *implied,
                           XorBinary **relations, size_t *relation_count,
                           double budget_ms)
{
    if (relations) *relations = NULL;
    if (relation_count) *relation_count = 0;
    if (!relations || !relation_count) {
        if (f && implied && f->varCount >= 0)
            for (int variable = 0; variable <= f->varCount; variable++) implied[variable] = -1;
        return -1;
    }
    return Preprocess(f, root_value, phase, implied, relations, relation_count, NULL, NULL, NULL, NULL, NULL, budget_ms);
}

/* 功能：受限XOR预处理并交付宽度2..6的RREF逻辑后果。
 * 输入：基本参数同头文件；short_rows/short_count非空。
 * 输出：1矛盾、0成功、-1跳过/失败；只成功时提交事实、相位和短行数组。 */
int XorPreprocessShortRelations(const Formula *f, const int8_t *root_value,
                                int8_t *phase, int8_t *implied,
                                XorShort **short_rows, size_t *short_count,
                                double budget_ms)
{
    if (short_rows) *short_rows = NULL;
    if (short_count) *short_count = 0;
    if (!short_rows || !short_count) {
        if (f && implied && f->varCount >= 0)
            for (int variable = 0; variable <= f->varCount; variable++) implied[variable] = -1;
        return -1;
    }
    return Preprocess(f, root_value, phase, implied, NULL, NULL, short_rows, short_count, NULL, NULL, NULL, budget_ms);
}

/* 功能：以条件假设调用同一受限消元核心，不把条件结论包装成全局结论。
 * 输入：f只读，assumptions/phase/implied各有n+1项且互不重叠。
 * 输出：0为条件一致及条件事实，1为仅在假设下矛盾，-1跳过/失败。
 * 条件：调用者须用相应负决策/假设保护原因子句，所有权同头文件。 */
int XorUnderAssumptions(const Formula *f, const int8_t *assumptions,
                        int8_t *phase, int8_t *implied, double budget_ms)
{
    return Preprocess(f, assumptions, phase, implied, NULL, NULL, NULL, NULL, NULL, NULL, NULL, budget_ms);
}

/* 功能：受限消元并原子交付一致基础RREF的连续矩阵。
 * 输入：基本参数同头文件；三个矩阵输出指针非空。
 * 输出：0交付矩阵及事实/phase，1矛盾或-1跳过时NULL/0/0且不提交。
 * 条件：输出矩阵由调用者free，变元及右端位保持原公式编号。 */
int XorPreprocessMatrix(const Formula *f, const int8_t *root_value,
                        int8_t *phase, int8_t *implied,
                        uint64_t **rows, size_t *row_count, size_t *words,
                        double budget_ms)
{
    if (rows) *rows = NULL;
    if (row_count) *row_count = 0;
    if (words) *words = 0;
    if (!rows || !row_count || !words) {
        if (f && implied && f->varCount >= 0)
            for (int variable = 0; variable <= f->varCount; variable++) implied[variable] = -1;
        return -1;
    }
    return Preprocess(f, root_value, phase, implied, NULL, NULL, NULL, NULL, rows, row_count, words, budget_ms);
}

/* 功能：查找已收集的变量集合，不新增散列表结点。
 * 输入：table只读，variables升序且互异，length取2..6，budget有效。
 * 输出：借用的组指针，未找到或超时NULL；不会重新分配表。 */
static const XorGroup *LookupGroup(const GroupTable *table, const uint16_t *variables,
                                  int length, Budget *budget)
{
    if (!table->capacity) return NULL;
    size_t position = GroupHash(variables, length) & (table->capacity - 1);
    while (table->groups[position].length) {
        if (BudgetExpired(budget, 1)) return NULL;
        const XorGroup *group = &table->groups[position];
        if (group->length == length &&
            !memcmp(group->variables, variables, (size_t)length * sizeof(uint16_t))) return group;
        position = (position + 1) & (table->capacity - 1);
    }
    return NULL;
}

/* 功能：标记不属于完整XOR组的非单位原子句中出现的原变量。
 * 输入：f只读，boundary有n+1项，预算为正有限CPU毫秒。
 * 输出：0提交精确结构标记，-1时全部置1；所有临时内存自行释放。
 * 条件：先完整收集再判断覆盖，不能只因看到一个奇偶模式就忽略原子句。 */
int XorBoundaryVariables(const Formula *f, int8_t *boundary, double budget_ms)
{
    if (!f || !boundary || f->varCount < 0) return -1;
    for (int variable = 0; variable <= f->varCount; variable++) boundary[variable] = 1;
    if (f->varCount < 1 || f->varCount > XOR_MAX_VARIABLES ||
        !isfinite(budget_ms) || budget_ms <= 0) return -1;
    Budget budget = {clock(), budget_ms, 0};
    if (budget.start == (clock_t)-1) return -1;
    GroupTable table;
    memset(&table, 0, sizeof(table));
    int8_t *candidate = (int8_t *)calloc((size_t)f->varCount + 1, 1);
    int result = -1;
    if (!candidate || !CollectGroups(f, &table, &budget)) goto cleanup;
    for (const ClauseNode *clause = f->head; clause; clause = clause->next) {
        uint16_t variables[6];
        unsigned mask;
        int length = NormalizeClause(clause, f->varCount, variables, &mask, &budget);
        if (length < 0) goto cleanup;
        if (length == 1) continue;
        if (length >= 2) {
            const XorGroup *group = LookupGroup(&table, variables, length, &budget);
            if (group && GroupRightHandSide(group, &table) >= 0) continue;
        }
        for (const LiteralNode *node = clause->head; node; node = node->next) {
            if (BudgetExpired(&budget, 1)) goto cleanup;
            int literal = node->literal;
            if (!literal || literal < -f->varCount || literal > f->varCount) goto cleanup;
            candidate[abs(literal)] = 1;
        }
    }
    if (BudgetExpired(&budget, 0)) goto cleanup;
    memcpy(boundary, candidate, (size_t)f->varCount + 1);
    result = 0;

cleanup:
    free(candidate);
    free(table.groups);
    free(table.unit_modes);
    return result;
}

typedef struct {
    int *parent;
    unsigned char *parity; /* value[v] XOR value[parent[v]]；0号恒为假。 */
    int variables;
} Equivalence;

/* 功能：迭代查找带奇偶的等价代表并压缩路径。
 * 输入：equivalence有效，variable取0..n，difference为可写输出。
 * 输出：代表编号及value[variable] XOR value[代表]，原位压缩内部路径。 */
static int FindRepresentative(Equivalence *equivalence, int variable, int *difference)
{
    int representative = variable, parity = 0;
    while (equivalence->parent[representative] != representative) {
        parity ^= equivalence->parity[representative];
        representative = equivalence->parent[representative];
    }
    int current = variable, remaining = parity;
    while (equivalence->parent[current] != current) {
        int next = equivalence->parent[current];
        int edge = equivalence->parity[current];
        equivalence->parent[current] = representative;
        equivalence->parity[current] = (unsigned char)remaining;
        remaining ^= edge;
        current = next;
    }
    *difference = parity;
    return representative;
}

/* 功能：加入已经证明的x_first XOR x_second = parity等价关系。
 * 输入：equivalence有效，变元可为常量0，parity取0/1。
 * 输出：矛盾1，否则0；有独立新合并时增加*changes，小编号始终为代表。 */
static int MergeEquivalent(Equivalence *equivalence, int first, int second,
                            int parity, int *changes)
{
    int left_parity, right_parity;
    int left = FindRepresentative(equivalence, first, &left_parity);
    int right = FindRepresentative(equivalence, second, &right_parity);
    int difference = parity ^ left_parity ^ right_parity;
    if (left == right) return difference != 0;
    if (left < right) {
        equivalence->parent[right] = left;
        equivalence->parity[right] = (unsigned char)difference;
    } else {
        equivalence->parent[left] = right;
        equivalence->parity[left] = (unsigned char)difference;
    }
    (*changes)++;
    return 0;
}

/* 功能：在不改原CNF的条件下，对等价替换后的子句重复进行单位传播。
 * 输入：f只读，equivalence只含已证事实，budget为整个闭包预算。
 * 输出：0到单位固定点，1遇到化简空子句/冲突，-1超时；合并计入changes。
 * 条件：同代表同号文字不重复计数，已真子句忽略，未定多文字子句不猜值。 */
static int PropagateEquivalentUnits(const Formula *f, Equivalence *equivalence,
                                    int *changes, Budget *budget)
{
    int before;
    do {
        before = *changes;
        for (const ClauseNode *clause = f->head; clause; clause = clause->next) {
            int satisfied = 0, single = 0, multiple = 0;
            for (const LiteralNode *node = clause->head; node; node = node->next) {
                if (BudgetExpired(budget, 1)) return -1;
                int literal = node->literal;
                if (!literal || literal < -f->varCount || literal > f->varCount) return -1;
                int parity;
                int representative = FindRepresentative(equivalence, abs(literal), &parity);
                if (!representative) {
                    if ((literal > 0) == (parity != 0)) { satisfied = 1; break; }
                    continue;
                }
                int mapped = (literal > 0) != (parity != 0) ? representative : -representative;
                if (!single) single = mapped;
                else if (single != mapped) multiple = 1;
            }
            if (satisfied || multiple) continue;
            if (!single) return 1;
            if (MergeEquivalent(equivalence, abs(single), 0, single > 0, changes)) return 1;
        }
        if (BudgetExpired(budget, 0)) return -1;
    } while (*changes != before);
    return 0;
}

/* 功能：对一条原子句作当前等价/常量替换并规范化最多6个代表。
 * 输入：原clause只读，equivalence为已证替换，输出数组有6项。
 * 输出：唯一代表数0..6，已真/重言/大于6跳过返回0，非法/超时-1。
 * 条件：原编号只在临时视图中映射，所有原子句和文字保持不变。 */
static int NormalizeEquivalentClause(const ClauseNode *clause, Equivalence *equivalence,
                                     uint16_t variables[6], unsigned *mask, Budget *budget)
{
    int literals[6], length = 0;
    for (const LiteralNode *node = clause->head; node; node = node->next) {
        if (BudgetExpired(budget, 1)) return -1;
        int literal = node->literal;
        if (!literal || literal < -equivalence->variables || literal > equivalence->variables) return -1;
        int parity;
        int representative = FindRepresentative(equivalence, abs(literal), &parity);
        if (!representative) {
            if ((literal > 0) == (parity != 0)) return 0;
            continue;
        }
        int mapped = (literal > 0) != (parity != 0) ? representative : -representative;
        int position = 0;
        while (position < length && abs(literals[position]) < representative) position++;
        if (position < length && abs(literals[position]) == representative) {
            if (literals[position] != mapped) return 0;
            continue;
        }
        if (length == 6) return 0;
        for (int j = length; j > position; j--) literals[j] = literals[j - 1];
        literals[position] = mapped;
        length++;
    }
    *mask = 0;
    for (int i = 0; i < length; i++) {
        variables[i] = (uint16_t)abs(literals[i]);
        if (literals[i] < 0) *mask |= 1u << i;
    }
    return length;
}

/* 功能：从当前等价归一化的原CNF视图严格收集完整XOR模式组。
 * 输入：f只读，equivalence已证且到单位固定点，table初始全零。
 * 输出：成功1，否则0；部分表分配由调用者清理。
 * 条件：仍要求全部同侧模式且无异侧，单位仅记已规范化的代表事实。 */
static int CollectEquivalentGroups(const Formula *f, Equivalence *equivalence,
                                   GroupTable *table, Budget *budget)
{
    table->unit_modes = (unsigned char *)calloc((size_t)f->varCount + 1, 1);
    if (!table->unit_modes) return 0;
    for (int length = 2; length <= 6; length++)
        for (unsigned mask = 0; mask < (1u << length); mask++)
            table->parity_patterns[length][Parity64(mask)] |= UINT64_C(1) << mask;
    for (const ClauseNode *clause = f->head; clause; clause = clause->next) {
        uint16_t variables[6];
        unsigned mask;
        int length = NormalizeEquivalentClause(clause, equivalence, variables, &mask, budget);
        if (length < 0) return 0;
        if (length == 1) table->unit_modes[variables[0]] |= (unsigned char)(1u << (mask ? 0 : 1));
        else if (length >= 2) {
            XorGroup *group = FindGroup(table, variables, length, budget);
            if (!group) return 0;
            group->patterns |= UINT64_C(1) << mask;
        }
    }
    return !BudgetExpired(budget, 0);
}

/* 功能：从RREF的单变量及二变量行合并已证明的事实/等价关系。
 * 输入：system一致且为RREF，equivalence含前轮后果，budget有效。
 * 输出：0成功、1与已有事实冲突、-1超时；新增独立合并计入changes。 */
static int MergeRrefConsequences(const LinearSystem *system, Equivalence *equivalence,
                                 int *changes, Budget *budget)
{
    for (int pivot = 0; pivot < system->variables; pivot++) {
        if (!system->occupied[pivot]) continue;
        const uint64_t *row = system->basis + (size_t)pivot * system->words;
        int variables[2], coefficients = 0;
        for (size_t word = 0; word < system->words && coefficients <= 2; word++) {
            uint64_t bits = row[word];
            if (word == (size_t)system->variables / 64)
                bits &= ~(UINT64_C(1) << (system->variables % 64));
            while (bits && coefficients <= 2) {
                if (coefficients < 2) variables[coefficients] = (int)(word * 64 + LowestBit(bits) + 1);
                coefficients++;
                bits &= bits - 1;
            }
        }
        int parity = (int)((row[system->variables / 64] >> (system->variables % 64)) & 1);
        if (coefficients == 1 || coefficients == 2)
            if (MergeEquivalent(equivalence, variables[0], coefficients == 2 ? variables[1] : 0,
                                parity, changes)) return 1;
        if (BudgetExpired(budget, (unsigned)system->words)) return -1;
    }
    return 0;
}

/* 功能：保留全部原XOR方程在当前等价/常量下的代数投影。
 * 输入：original为严格原组，equivalence含已证替换，system已可加入新行。
 * 输出：0一致、1投影得到矛盾、-1超时；重复代表系数用异或抵消。
 * 条件：不能只依赖重新分组；混合来源的同集合模式可能遮住某原方程，
 *       这些原方程仍须保留，以使最终phase满足整个已证线性子系统。 */
static int InsertOriginalProjection(const GroupTable *original, Equivalence *equivalence,
                                    LinearSystem *system, Budget *budget)
{
    for (size_t i = 0; i < original->capacity; i++) {
        if (BudgetExpired(budget, 1)) return -1;
        const XorGroup *group = &original->groups[i];
        if (!group->length) continue;
        int rhs = GroupRightHandSide(group, original);
        if (rhs < 0) continue;
        memset(system->row, 0, system->words * sizeof(uint64_t));
        for (int j = 0; j < group->length; j++) {
            int parity;
            int representative = FindRepresentative(equivalence, group->variables[j], &parity);
            rhs ^= parity;
            if (representative)
                system->row[(representative - 1) / 64] ^= UINT64_C(1) << ((representative - 1) % 64);
        }
        if (rhs) system->row[system->variables / 64] |= UINT64_C(1) << (system->variables % 64);
        int result = InsertRow(system, budget);
        if (result) return result;
    }
    return 0;
}

/* 功能：完成等价单位传播/XOR消元闭包，并以原变元编号原子提交结果。
 * 输入：条件同头文件，根事实只读且已证明，所有输出指针有效。
 * 输出：0成功、1已证矛盾、-1资源/预算失败或无原非平凡XOR。
 * 条件：每轮只合并严格逻辑后果，有限n次独立合并保证闭包终止；
 *       外部phase/事实/关系只有完整验证成功后修改，所有临时分配释放。 */
int XorPreprocessClosure(const Formula *f, const int8_t *root_value,
                         int8_t *phase, int8_t *implied,
                         XorBinary **relations, size_t *relation_count,
                         double budget_ms)
{
    if (relations) *relations = NULL;
    if (relation_count) *relation_count = 0;
    if (!f || !implied || f->varCount < 0) return -1;
    for (int variable = 0; variable <= f->varCount; variable++) implied[variable] = -1;
    if (!relations || !relation_count || !root_value || !phase || f->varCount < 1 ||
        f->varCount > XOR_MAX_VARIABLES || !isfinite(budget_ms) || budget_ms <= 0) return -1;
    Budget budget = {clock(), budget_ms, 0};
    if (budget.start == (clock_t)-1) return -1;
    for (int variable = 1; variable <= f->varCount; variable++)
        if (root_value[variable] < -1 || root_value[variable] > 1) return -1;

    GroupTable original, projected;
    LinearSystem system;
    Equivalence equivalence;
    memset(&original, 0, sizeof(original));
    memset(&projected, 0, sizeof(projected));
    memset(&system, 0, sizeof(system));
    memset(&equivalence, 0, sizeof(equivalence));
    int8_t *unknown = NULL, *candidate = NULL, *facts = NULL;
    XorBinary *binary = NULL;
    int result = -1, changes = 0, has_xor = 0;
    size_t count = 0;
    if (!CollectGroups(f, &original, &budget)) goto cleanup;
    for (size_t i = 0; i < original.capacity; i++) {
        if (BudgetExpired(&budget, 1)) goto cleanup;
        if (original.groups[i].length && GroupRightHandSide(&original.groups[i], &original) >= 0) {
            has_xor = 1;
            break;
        }
    }
    if (!has_xor || !InitSystem(&system, f->varCount)) goto cleanup;
    size_t bytes = (size_t)f->varCount + 1;
    equivalence.variables = f->varCount;
    equivalence.parent = (int *)malloc(bytes * sizeof(int));
    equivalence.parity = (unsigned char *)calloc(bytes, 1);
    unknown = (int8_t *)malloc(bytes);
    candidate = (int8_t *)malloc(bytes);
    facts = (int8_t *)malloc(bytes);
    if (!equivalence.parent || !equivalence.parity || !unknown || !candidate || !facts) goto cleanup;
    for (int variable = 0; variable <= f->varCount; variable++) equivalence.parent[variable] = variable;
    memset(unknown, -1, bytes);
    for (int variable = 1; variable <= f->varCount; variable++)
        if (root_value[variable] != -1)
            if (MergeEquivalent(&equivalence, variable, 0, root_value[variable], &changes)) {
                result = 1;
                goto cleanup;
            }

    for (;;) {
        int propagation = PropagateEquivalentUnits(f, &equivalence, &changes, &budget);
        if (propagation == 1) { result = 1; goto cleanup; }
        if (propagation < 0 || !CollectEquivalentGroups(f, &equivalence, &projected, &budget)) goto cleanup;
        memset(system.basis, 0, (size_t)system.variables * system.words * sizeof(uint64_t));
        memset(system.occupied, 0, (size_t)system.variables);
        int eliminated = BuildSystem(&projected, &system, unknown, &budget);
        if (eliminated == 1) { result = 1; goto cleanup; }
        if (eliminated < 0) goto cleanup;
        eliminated = InsertOriginalProjection(&original, &equivalence, &system, &budget);
        if (eliminated == 1) { result = 1; goto cleanup; }
        if (eliminated < 0 || !ReduceToRref(&system, &budget)) goto cleanup;
        int before = changes;
        int merged = MergeRrefConsequences(&system, &equivalence, &changes, &budget);
        if (merged == 1) { result = 1; goto cleanup; }
        if (merged < 0) goto cleanup;
        if (changes == before) break;
        free(projected.groups);
        free(projected.unit_modes);
        memset(&projected, 0, sizeof(projected));
    }

    memset(facts, -1, bytes);
    if (!MakeCandidate(&system, phase, candidate, facts, &budget)) goto cleanup;
    binary = (XorBinary *)malloc((size_t)f->varCount * sizeof(XorBinary));
    if (!binary) goto cleanup;
    for (int variable = 1; variable <= f->varCount; variable++) {
        int parity;
        int representative = FindRepresentative(&equivalence, variable, &parity);
        facts[variable] = representative == 0 ? (int8_t)parity : -1;
        if (representative && representative != variable) {
            binary[count].first = representative;
            binary[count].second = variable;
            binary[count].parity = (int8_t)parity;
            count++;
        }
    }
    /* 以代表的线性解提升所有原变量；从大编号向小编号写回，
     * 读取更小的representative时它仍保存线性系统给出的代表值。 */
    for (int variable = f->varCount; variable >= 1; variable--) {
        int parity;
        int representative = FindRepresentative(&equivalence, variable, &parity);
        candidate[variable] = representative == 0 ? (int8_t)parity :
            (int8_t)(candidate[representative] ^ parity);
        if (BudgetExpired(&budget, 1)) goto cleanup;
    }
    if (!ValidateCandidate(&original, f->varCount, root_value, candidate, &budget)) goto cleanup;
    if (!count) { free(binary); binary = NULL; }
    memcpy(implied, facts, bytes);
    memcpy(phase + 1, candidate + 1, (size_t)f->varCount);
    *relations = binary;
    *relation_count = count;
    binary = NULL;
    result = 0;

cleanup:
    free(binary);
    free(unknown);
    free(candidate);
    free(facts);
    free(equivalence.parent);
    free(equivalence.parity);
    free(system.basis);
    free(system.row);
    free(system.occupied);
    free(original.groups);
    free(original.unit_modes);
    free(projected.groups);
    free(projected.unit_modes);
    return result;
}
