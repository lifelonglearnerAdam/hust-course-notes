#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "solver.h"

/* 基本DPLL：链表公式、单子句传播、最短子句首文字分裂、递归回溯。
 * 不使用观察文字、VSIDS、冲突学习或重启。入口复制公式，调用者的
 * 公式不被修改；每个分支另存赋值，失败分支不会污染另一个分支。
 * 重复文字合并、重言子句删除只做等价归一化，不改变可满足性。
 */
typedef struct {
    clock_t start;
    double limit_ms;
} SearchContext;

/* 功能：检查本次搜索是否达到CPU时间上限。
 * 输入：ctx为有效搜索上下文，limit_ms为0时不限时。
 * 输出：达到上限返回1，否则0；不改变上下文。 */
static int TimedOut(const SearchContext *ctx)
{
    return ctx->limit_ms > 0.0 &&
        (double)(clock() - ctx->start) * 1000.0 / CLOCKS_PER_SEC >= ctx->limit_ms;
}

/* 功能：释放一个子句及其全部文字结点。
 * 输入：clause非空，调用者已将其从公式链表摘除。
 * 输出：无返回值；clause及文字指针失效。 */
static void FreeClause(ClauseNode *clause)
{
    LiteralNode *lit = clause->head;
    while (lit) {
        LiteralNode *next = lit->next;
        free(lit);
        lit = next;
    }
    free(clause);
}

/* 功能：合并重复文字、删除重言子句，并检查空子句。
 * 输入：f为可修改的合法公式副本，ctx为搜索时间上下文。
 * 输出：0正常、1有空子句、-1超时；正常时回填实际子句数。
 * 条件：仅做等价化简；删除的结点由本函数释放。 */
static int NormalizeFormula(Formula *f, const SearchContext *ctx)
{
    ClauseNode **link = &f->head;
    int count = 0;
    while (*link) {
        if (TimedOut(ctx)) return -1;
        ClauseNode *clause = *link;
        int tautology = 0;
        for (LiteralNode *a = clause->head; a && !tautology; a = a->next) {
            LiteralNode **other = &a->next;
            while (*other) {
                if (TimedOut(ctx)) return -1;
                if ((*other)->literal == -a->literal) {
                    tautology = 1;
                    break;
                }
                if ((*other)->literal == a->literal) {
                    LiteralNode *duplicate = *other;
                    *other = duplicate->next;
                    free(duplicate);
                    clause->size--;
                } else {
                    other = &(*other)->next;
                }
            }
        }
        if (tautology) {
            *link = clause->next;
            FreeClause(clause);
        } else {
            if (!clause->head) return 1;
            count++;
            link = &clause->next;
        }
    }
    f->clauseCount = count;
    return 0;
}

/* 功能：把lit置真，删除满足子句及所有变假的文字。
 * 输入：f为搜索副本；lit在变元范围内，assign记录当前分支赋值。
 * 输出：0化简成功、1冲突、-1超时；原位更新f和assign。
 * 条件：被删除结点由本函数释放，失败后的副本仍由调用者销毁。 */
static int AssignLiteral(Formula *f, int lit, int *assign, const SearchContext *ctx)
{
    int var = lit > 0 ? lit : -lit;
    int value = lit > 0;
    if (assign[var] != -1 && assign[var] != value) return 1;
    assign[var] = value;
    ClauseNode **link = &f->head;
    while (*link) {
        if (TimedOut(ctx)) return -1;
        ClauseNode *clause = *link;
        int satisfied = 0;
        for (LiteralNode *node = clause->head; node; node = node->next)
            if (node->literal == lit) { satisfied = 1; break; }
        if (satisfied) {
            *link = clause->next;
            FreeClause(clause);
            f->clauseCount--;
            continue;
        }
        LiteralNode **node = &clause->head;
        while (*node) {
            if ((*node)->literal == -lit) {
                LiteralNode *dead = *node;
                *node = dead->next;
                free(dead);
                clause->size--;
            } else {
                node = &(*node)->next;
            }
        }
        if (!clause->head) return 1;
        link = &clause->next;
    }
    return 0;
}

/* 功能：单位传播后按最短子句首文字递归分裂并回溯。
 * 输入：f为已归一化的可修改副本，assign为本分支账本，ctx为限时。
 * 输出：SATISFIED/UNSATISFIED/UNKNOWN；SAT时更新assign。
 * 条件：每个分支独立复制公式和赋值，内部临时副本由本函数释放。 */
static int Search(Formula *f, int *assign, const SearchContext *ctx)
{
    /* 传播到不再有单子句；空公式SAT，空子句UNSAT。 */
    for (;;) {
        if (TimedOut(ctx)) return UNKNOWN;
        int unit = 0;
        for (ClauseNode *clause = f->head; clause; clause = clause->next) {
            if (!clause->head) return UNSATISFIED;
            if (clause->size == 1) { unit = clause->head->literal; break; }
        }
        if (!unit) break;
        int result = AssignLiteral(f, unit, assign, ctx);
        if (result == -1) return UNKNOWN;
        if (result == 1) return UNSATISFIED;
    }
    if (!f->head) return SATISFIED;

    ClauseNode *best = f->head;
    for (ClauseNode *clause = best->next; clause; clause = clause->next)
        if (clause->size < best->size) best = clause;
    int branch = best->head->literal;
    size_t bytes = ((size_t)f->varCount + 1) * sizeof(int);
    for (int polarity = 0; polarity < 2; polarity++) {
        if (TimedOut(ctx)) return UNKNOWN;
        Formula *copy = CopyFormula(f);
        int *branchAssign = (int *)malloc(bytes);
        if (!copy || !branchAssign) {
            DestroyFormula(copy);
            free(branchAssign);
            fprintf(stderr, "错误：基本DPLL内存不足，结果未定\n");
            return UNKNOWN;
        }
        memcpy(branchAssign, assign, bytes);
        int simplified = AssignLiteral(copy, polarity ? -branch : branch, branchAssign, ctx);
        int result = simplified == -1 ? UNKNOWN :
            (simplified == 1 ? UNSATISFIED : Search(copy, branchAssign, ctx));
        if (result == SATISFIED) memcpy(assign, branchAssign, bytes);
        free(branchAssign);
        DestroyFormula(copy);
        if (result != UNSATISFIED) return result;
    }
    return UNSATISFIED;
}

/* 功能：用基本DPLL求解，不设CPU时间上限。
 * 输入：f为合法只读公式，assign有varCount+1个int（0号不用）。
 * 输出：求解状态；SAT时写完整模型，不修改f，接口同DpllLimit。 */
int Dpll(Formula *f, int *assign)
{
    return DpllLimit(f, assign, 0.0);
}

/* 功能：复制、归一化并用基本DPLL限时求解。
 * 输入：f为合法公式；assign有varCount+1个int；limit_ms非负，0不限时。
 * 输出：SATISFIED/UNSATISFIED/UNKNOWN；仅SAT写完整模型。
 * 条件：f不修改，全部搜索副本内部释放；超时/分配失败为UNKNOWN，
 *       时间检查在搜索检查点执行，不是硬墙钟截止。 */
int DpllLimit(Formula *f, int *assign, double limit_ms)
{
    SearchContext ctx = {clock(), limit_ms};
    if (!f || !assign || f->varCount < 0) return UNKNOWN;
    Formula *copy = CopyFormula(f);
    size_t bytes = ((size_t)f->varCount + 1) * sizeof(int);
    int *working = (int *)malloc(bytes);
    if (!copy || !working) {
        DestroyFormula(copy);
        free(working);
        fprintf(stderr, "错误：基本DPLL内存不足，结果未定\n");
        return UNKNOWN;
    }
    for (int v = 0; v <= f->varCount; v++) working[v] = -1;
    int normalized = NormalizeFormula(copy, &ctx);
    int result = normalized == -1 ? UNKNOWN :
        (normalized == 1 ? UNSATISFIED : Search(copy, working, &ctx));
    if (result == SATISFIED) {
        /* 空公式可能留有自由变元；任选真值补全模型。 */
        for (int v = 1; v <= f->varCount; v++)
            assign[v] = working[v] == -1 ? 1 : working[v];
    }
    free(working);
    DestroyFormula(copy);
    return result;
}
