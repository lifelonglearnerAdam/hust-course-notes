/* ============================================================
 * solver.h —— SAT求解引擎的共用接口
 *
 * 链接benchmarks/solver_dpll_basic.c时为链表递归基本DPLL；
 * 链接solver.c时为含1-UIP学习与非顺序回跳的CDCL扩展。
 * CDCL还使用双观察、VSIDS堆、相位保存、15项Luby前缀循环重启
 * 和LBD学习子句削减；共用Dpll入口名不表示两者都是纯DPLL。
 * ============================================================ */
#ifndef SOLVER_H
#define SOLVER_H

#include "cnfparser.h"

/* 求解结果状态码 */
#define SATISFIED    1
#define UNSATISFIED  0
#define UNKNOWN     -1   /* 未完成求解：超时，或基本DPLL检测到分配失败 */

/* 功能：使用所链接的求解引擎求解，不设置CPU上限。
 * 输入：f为合法公式，assign为调用者提供的varCount+1个int（0号不用）。
 * 输出：SATISFIED/UNSATISFIED，基本DPLL检测到分配失败时UNKNOWN；
 *       仅SAT时写完整0/1模型，不修改f，不接管调用者内存。 */
int Dpll(Formula *f, int *assign);

/* 功能：使用所链接的引擎进行CPU时间限时求解。
 * 输入：f/assign条件同Dpll，limit_ms为非负毫秒值，0表示不限时。
 * 输出：SATISFIED/UNSATISFIED/UNKNOWN；仅SAT写模型，不修改f。
 * 条件：限时在引擎检查点检测，可能超额，不是硬墙钟截止；
 *       当前CDCL要求内部内存分配成功，基本DPLL检测失败返回UNKNOWN。 */
int DpllLimit(Formula *f, int *assign, double limit_ms);

#endif
