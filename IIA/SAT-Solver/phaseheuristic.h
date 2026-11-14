#ifndef PHASEHEURISTIC_H
#define PHASEHEURISTIC_H
#include <stdint.h>
#include "cnfparser.h"

/* 功能：在有限CPU预算内计算较少违例的赋值，作为DPLL决策极性。
 * 输入：f只读；fixed/phase长度varCount+1，fixed为根层已证值或-1。
 * 输出：1表示候选满足全部原子句，0表示只找到部分满足候选，-1表示
 *       跳过或内存失败；成功时写phase，不改变fixed或公式。
 * 条件：本函数不返回SAT/UNSAT判定，调用者仍执行DPLL确认。 */
int SeedLocalPhases(const Formula *f, const int8_t *fixed,
                    int8_t *phase, double budget_ms);
#endif
