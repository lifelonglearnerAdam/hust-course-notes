#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <string.h>
#include "cnfparser.h"

/* 功能：用构建期尾指针追加一个文字，更新子句大小。
 * 输入：clause及tail非空；lit为已验证的非零文字。
 * 输出：成功1，分配失败或大小溢出0；新结点归clause所有。 */
static int AppendLiteral(ClauseNode *clause, LiteralNode **tail, int lit)
{
    if (clause->size == INT_MAX) return 0;
    LiteralNode *node = (LiteralNode *)malloc(sizeof(LiteralNode));
    if (!node) return 0;
    node->literal = lit;
    node->next = NULL;
    if (*tail) (*tail)->next = node;
    else clause->head = node;
    *tail = node;
    clause->size++;
    return 1;
}

/* 功能：用构建期尾指针向公式追加空子句。
 * 输入：f及tail非空，tail指向当前尾结点或NULL。
 * 输出：新结点归f所有，失败返回NULL；子句计数由调用者更新。 */
static ClauseNode *AppendClause(Formula *f, ClauseNode **tail)
{
    ClauseNode *node = (ClauseNode *)malloc(sizeof(ClauseNode));
    if (!node) return NULL;
    node->head = NULL;
    node->size = 0;
    node->next = NULL;
    if (*tail) (*tail)->next = node;
    else f->head = node;
    *tail = node;
    return node;
}

/* 功能：以C99动态缓冲读取一行，不设置固定行长限制。
 * 输入：fp为可读流；line/capacity是可复用的缓冲及容量。
 * 输出：1读到一行，0为EOF，-1为读取/分配失败或NUL字节。
 * 条件：缓冲可能被重分配，所有出口均由调用者free(*line)。 */
static int ReadLine(FILE *fp, char **line, size_t *capacity)
{
    size_t length = 0;
    int ch;
    while ((ch = fgetc(fp)) != EOF) {
        if (ch == '\0') return -1;
        if (length == SIZE_MAX - 1) return -1;
        if (length + 1 >= *capacity) {
            size_t next = *capacity ? *capacity : 128;
            if (next <= length + 1)
                next = next <= SIZE_MAX / 2 ? next * 2 : SIZE_MAX;
            char *buffer = (char *)realloc(*line, next);
            if (!buffer) return -1;
            *line = buffer;
            *capacity = next;
        }
        (*line)[length++] = (char)ch;
        if (ch == '\n') break;
    }
    if (ferror(fp)) return -1;
    if (!length) return 0;
    (*line)[length] = '\0';
    return 1;
}

/* 功能：跳过空白并取下一个token，就地写入结束符。
 * 输入：cursor指向可修改且以NUL结束的行缓冲。
 * 输出：借用的token指针或NULL，并推进cursor；不分配内存。 */
static char *NextToken(char **cursor)
{
    char *start;
    while (isspace((unsigned char)**cursor)) (*cursor)++;
    if (!**cursor) return NULL;
    start = *cursor;
    while (**cursor && !isspace((unsigned char)**cursor)) (*cursor)++;
    if (**cursor) *(*cursor)++ = '\0';
    return start;
}

/* 功能：严格解析完整十进制整数，拒绝整数前缀和范围溢出。
 * 输入：token为待解析文本；minimum/maximum为闭区间，value非空。
 * 输出：成功1并写value，失败0且不写value；不接管token。 */
static int ParseInteger(const char *token, int minimum, int maximum, int *value)
{
    char *end;
    long parsed;
    if (!token || !*token) return 0;
    errno = 0;
    parsed = strtol(token, &end, 10);
    if (end == token || *end || errno == ERANGE ||
        parsed < minimum || parsed > maximum) return 0;
    *value = (int)parsed;
    return 1;
}

/* 功能：解析DIMACS CNF并建立双层链表，校验头部、文字及结束0。
 * 输入：filename为文件路径；子句可跨行，头部数量不符仅警告。
 * 输出：成功返回拥有全部结点的公式，clauseCount为实际数量；
 *       格式/读取/分配失败返回NULL，调用者用DestroyFormula释放。 */
Formula *ParseCnfFile(const char *filename)
{
    FILE *fp;
    Formula *f = NULL;
    ClauseNode *clause = NULL, *clauseTail = NULL;
    LiteralNode *literalTail = NULL;
    char *line = NULL;
    size_t capacity = 0;
    int status, hasHeader = 0, declaredClauses = 0;
    const char *error = "内存不足或文件读取失败";

    if (!filename) return NULL;
    fp = fopen(filename, "r");
    if (!fp) {
        printf("错误：无法打开文件 %s\n", filename);
        return NULL;
    }
    f = (Formula *)malloc(sizeof(Formula));
    if (!f) goto fail;
    f->head = NULL;
    f->varCount = 0;
    f->clauseCount = 0;

    while ((status = ReadLine(fp, &line, &capacity)) == 1) {
        char *cursor = line;
        char *token;
        while (isspace((unsigned char)*cursor)) cursor++;
        if (!*cursor || *cursor == 'c') continue; /* 注释必须从行首开始。 */
        token = NextToken(&cursor);
        if (!strcmp(token, "p")) {
            /* solver.c 的观察编码用 2*n+2，分析缓冲用 2*n+4；
             * 此上限来自 int 表示范围，而非任意的资源配额。 */
            int maxVars = (INT_MAX - 4) / 2;
            error = "p 行必须是唯一的 p cnf 非负变元数 非负子句数";
            if (hasHeader || !(token = NextToken(&cursor)) ||
                strcmp(token, "cnf") ||
                !ParseInteger(NextToken(&cursor), 0, maxVars, &f->varCount) ||
                !ParseInteger(NextToken(&cursor), 0, INT_MAX, &declaredClauses) ||
                NextToken(&cursor)) goto fail;
            hasHeader = 1;
            error = "内存不足或文件读取失败";
            continue;
        }
        error = "缺少 p cnf 头部或文字不是范围内的完整整数";
        if (!hasHeader) goto fail;
        do {
            int lit;
            if (!ParseInteger(token, -f->varCount, f->varCount, &lit)) goto fail;
            error = "内存不足或公式超出 int 可表示范围";
            if (!clause) {
                /* solver.c 建库需额外一格：actualClauseCount + 1。 */
                if (f->clauseCount == INT_MAX - 1) goto fail;
                clause = AppendClause(f, &clauseTail);
                if (!clause) goto fail;
                literalTail = NULL;
            }
            if (lit == 0) {
                f->clauseCount++;
                clause = NULL;
            } else if (!AppendLiteral(clause, &literalTail, lit)) goto fail;
            error = "文字不是范围内的完整整数";
        } while ((token = NextToken(&cursor)) != NULL);
        error = "内存不足或文件读取失败";
    }
    if (status < 0) goto fail;
    error = "缺少 p cnf 头部或末尾子句缺少 0";
    if (!hasHeader || clause) goto fail;
    free(line);
    if (fclose(fp) != 0) {
        DestroyFormula(f);
        return NULL;
    }
    /* 保留旧版对子句数不一致的兼容警告，但元数据必须反映实际链表。 */
    if (f->clauseCount != declaredClauses)
        printf("警告：p 行声明 %d 个子句，实际解析 %d 个\n",
               declaredClauses, f->clauseCount);
    return f;

fail:
    printf("错误：%s\n", error);
    free(line);
    fclose(fp);
    DestroyFormula(f);
    return NULL;
}

/* 功能：释放公式及全部子句、文字结点。
 * 输入：f为本模块创建的公式或NULL。
 * 输出：无返回值；非NULL公式失效，NULL无需处理。 */
void DestroyFormula(Formula *f)
{
    if (!f) return;
    ClauseNode *c = f->head;
    while (c) {
        LiteralNode *l = c->head;
        while (l) {
            LiteralNode *tmp = l;
            l = l->next;
            free(tmp);
        }
        ClauseNode *tmpc = c;
        c = c->next;
        free(tmpc);
    }
    free(f);
}

/* 功能：深拷贝公式元数据和链表，不修改原公式。
 * 输入：src为合法公式或NULL。
 * 输出：独立拥有结点的新公式，失败返回NULL并清理部分拷贝；
 *       调用者用DestroyFormula释放返回值。 */
Formula *CopyFormula(const Formula *src)
{
    ClauseNode *clauseTail = NULL;
    if (!src) return NULL;
    Formula *dst = (Formula *)malloc(sizeof(Formula));
    if (!dst) return NULL;
    dst->head = NULL;
    dst->varCount = src->varCount;
    dst->clauseCount = src->clauseCount;
    for (ClauseNode *c = src->head; c; c = c->next) {
        LiteralNode *literalTail = NULL;
        ClauseNode *nc = AppendClause(dst, &clauseTail);
        if (!nc) goto fail;
        for (LiteralNode *l = c->head; l; l = l->next)
            if (!AppendLiteral(nc, &literalTail, l->literal)) goto fail;
    }
    return dst;

fail:
    DestroyFormula(dst);
    return NULL;
}

/* 功能：打印公式元数据及每条子句，供人工核对解析结果。
 * 输入：f为只读公式或NULL。
 * 输出：写stdout，无返回值；不改变公式，NULL不输出。 */
void PrintFormula(const Formula *f)
{
    if (!f) return;
    printf("变元数: %d, 子句数: %d\n", f->varCount, f->clauseCount);
    int idx = 1;
    for (ClauseNode *c = f->head; c; c = c->next, idx++) {
        printf("子句 %d: ", idx);
        for (LiteralNode *l = c->head; l; l = l->next)
            printf("%d ", l->literal);
        printf("0\n");
    }
}
