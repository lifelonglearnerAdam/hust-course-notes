#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include "phaseheuristic.h"
#include <limits.h>
#include <math.h>

/* 功能：更新本次调用私有的xorshift32随机状态。
 * 输入：state非空且值非0；输出：下一伪随机整数，不使用全局状态。 */
static uint32_t NextRandom(uint32_t *state)
{
    uint32_t x = *state;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    return *state = x;
}

/* 功能：计算子句当前为真的文字数量。
 * 输入：只读子句与0/1赋值；输出：数量，并在非0时写一个真文字变元。 */
static int EvaluateClause(const ClauseNode *clause, const int8_t *value, int *sole)
{
    int count = 0;
    for (LiteralNode *lit = clause->head; lit; lit = lit->next) {
        int var = lit->literal > 0 ? lit->literal : -lit->literal;
        if (value[var] == (lit->literal > 0)) { count++; *sole = var; }
    }
    return count;
}

/* 功能：在固定根事实下用有界概率局部搜索建议下一阶段的决策极性。
 * 输入：f合法只读，fixed/phase各有n+1项，fixed取-1/0/1，预算正有限。
 * 输出：1完整候选、0当前最佳候选、-1资源/参数跳过；只更新phase。
 * 条件：不返回SAT/UNSAT判定，不改变公式或fixed；最终结果由CDCL确认。
 *       每次独立使用种子0x9e3779b9，200000翻转为一次重新随机赋值周期。 */
int SeedLocalPhases(const Formula *f, const int8_t *fixed,
                    int8_t *phase, double budget_ms)
{
    if (!f || !fixed || !phase || !isfinite(budget_ms) || budget_ms <= 0 || f->varCount > 8192 ||
        f->varCount < 1 || f->clauseCount < 1) return -1;
    int n = f->varCount, m = f->clauseCount, literals = 0;
    for (int v = 1; v <= n; v++) if (fixed[v] < -1 || fixed[v] > 1) return -1;
    clock_t start = clock();
    ClauseNode **clauses = malloc((size_t)m * sizeof(*clauses));
    int8_t *value = malloc((size_t)n + 1);
    int *offset = calloc((size_t)n + 2, sizeof(int));
    int *count = malloc((size_t)m * sizeof(int));
    int *sole = malloc((size_t)m * sizeof(int));
    int *breaks = calloc((size_t)n + 1, sizeof(int));
    int *unsat = malloc((size_t)m * sizeof(int));
    int *position = malloc((size_t)m * sizeof(int));
    int *fill = calloc((size_t)n + 1, sizeof(int));
    int *occurrence = NULL;
    int solved = 0, best = m + 1;
    if (!clauses || !value || !offset || !count || !sole || !breaks ||
        !unsat || !position || !fill) { solved = -1; goto done; }
    int ci = 0;
    for (ClauseNode *c = f->head; c; c = c->next) {
        clauses[ci++] = c;
        for (LiteralNode *l = c->head; l; l = l->next) {
            int v = l->literal > 0 ? l->literal : -l->literal;
            if (literals == INT_MAX) { solved = -1; goto done; }
            offset[v + 1]++; literals++;
        }
    }
    for (int v = 1; v <= n; v++) offset[v + 1] += offset[v];
    occurrence = malloc(((size_t)literals + 1) * sizeof(int));
    if (!occurrence) { solved = -1; goto done; }
    for (int c = 0; c < m; c++)
        for (LiteralNode *l = clauses[c]->head; l; l = l->next) {
            int v = l->literal > 0 ? l->literal : -l->literal;
            occurrence[offset[v] + fill[v]++] = c;
        }
    uint32_t random = 0x9e3779b9u;

    for (int tries = 0; !solved; tries++) {
        memset(breaks, 0, ((size_t)n + 1) * sizeof(int));
        value[0] = 0;
        for (int v = 1; v <= n; v++)
            value[v] = fixed[v] >= 0 ? fixed[v] : (int8_t)(NextRandom(&random) & 1u);
        int bad = 0;
        for (int c = 0; c < m; c++) {
            count[c] = EvaluateClause(clauses[c], value, &sole[c]);
            position[c] = -1;
            if (count[c] == 0) { position[c] = bad; unsat[bad++] = c; }
            if (count[c] == 1) breaks[sole[c]]++;
        }
        for (int step = 0; step < 200000; step++) {
            if (bad < best) { best = bad; memcpy(phase, value, (size_t)n + 1); }
            if (bad == 0) { solved = 1; break; }
            if ((step & 1023) == 0 && (double)(clock()-start)*1000.0/CLOCKS_PER_SEC >= budget_ms) goto done;
            int chosen = unsat[NextRandom(&random) % (uint32_t)bad];
            double total = 0;
            for (LiteralNode *l = clauses[chosen]->head; l; l = l->next) {
                int v = l->literal > 0 ? l->literal : -l->literal;
                if (fixed[v] >= 0) continue;
                double cost = 1.0 + breaks[v]; total += 1.0 / (cost * cost);
            }
            if (total <= 0) goto done;
            double target = ((double)NextRandom(&random) / 4294967296.0) * total;
            int variable = 0;
            for (LiteralNode *l = clauses[chosen]->head; l; l = l->next) {
                int v = l->literal > 0 ? l->literal : -l->literal;
                if (fixed[v] >= 0) continue;
                double cost = 1.0 + breaks[v]; target -= 1.0 / (cost * cost);
                variable = v;
                if (target <= 0) break;
            }
            value[variable] ^= 1;
            for (int index = offset[variable]; index < offset[variable+1]; index++) {
                int c = occurrence[index], old = count[c];
                if (old == 1) breaks[sole[c]]--;
                count[c] = EvaluateClause(clauses[c], value, &sole[c]);
                if (old == 0 && count[c] > 0) {
                    int at = position[c]; unsat[at] = unsat[--bad];
                    position[unsat[at]] = at; position[c] = -1;
                } else if (old > 0 && count[c] == 0) {
                    position[c] = bad; unsat[bad++] = c;
                }
                if (count[c] == 1) breaks[sole[c]]++;
            }
        }
    }
done:

    free(clauses);free(value);free(offset);free(count);free(sole);free(breaks);free(unsat);free(position);free(fill);free(occurrence);
    return solved;
}
