#ifndef LINEARPROPAGATION_H
#define LINEARPROPAGATION_H
#include <stdint.h>
#include <stddef.h>

typedef struct LinearContext LinearContext;
typedef int (*LinearEmitter)(void *user, int conclusion, const int *conditions, int count);

/* 功能：接管一次预处理证明的RREF矩阵，建立可复用的条件传播工作区。
 * 输入：n为变元数；rows含count行，每行words个uint64_t，位n是右端。
 * 输出：新上下文或NULL；无论成功失败均接管并释放rows，使用完需销毁。
 * 条件：方程必须在已证根事实下由原CNF蕴含；n<=8192，工作区<=32MiB。 */
LinearContext *CreateLinearContext(int n, uint64_t *rows, size_t count, size_t words);

/* 功能：先消去仅在线性子系统中使用的内部变元，再压缩缓存边界方程。
 * 输入：矩阵条件同上；boundary有n+1项，非线性原子句使用的变元为1；
 *       root是已证根事实，budget_ms为正CPU预算。
 * 输出：上下文或NULL，始终接管rows；超预算保守地退回未投影的矩阵。
 * 条件：只做等价行运算并保留边界逻辑后果；原CNF由调用者完整保留。 */
LinearContext *CreateProjectedLinearContext(int n, uint64_t *rows, size_t count,
                                           size_t words, const int8_t *boundary,
                                           const int8_t *root, double budget_ms);

/* 功能：释放矩阵和条件传播工作区。
 * 输入：context为有效上下文或NULL。
 * 输出：无返回值；释放后指针失效。 */
void DestroyLinearContext(LinearContext *context);

/* 功能：代入当前赋值并消元，输出带明确条件的单位推导或矛盾子句。
 * 输入：value/level各有n+1项；根层事实level=0，预算为正CPU毫秒。
 * 输出：0正常结束、1回调要求停止、-1预算/资源跳过；不判断整个SAT问题。
 * 条件：emit(conclusion,conditions,count)中conditions是当前已赋值文字
 *       的否定；conclusion非0表示推导文字，0表示条件自身矛盾。
 *       每次回调所给析取子句均由基础方程和根事实蕴含；返回0停止。
 *       回调可追加赋值，但不得回溯或更改进入本次调用前的赋值。 */
int ScanLinearConsequences(LinearContext *context, const int8_t *value, const int *level,
                           double budget_ms, LinearEmitter emit, void *user);
#endif
