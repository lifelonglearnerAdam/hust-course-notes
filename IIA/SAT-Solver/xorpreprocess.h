#ifndef XORPREPROCESS_H
#define XORPREPROCESS_H

#include <stdint.h>
#include <stddef.h>
#include "cnfparser.h"

/* 已经RREF证明的二元关系：x_first XOR x_second = parity，first<second。
 * parity为0表示相等，为1表示相反；它不表示最终CNF已经可满足。 */
typedef struct {
    int first;
    int second;
    int8_t parity;
} XorBinary;

/* 已经RREF证明的短行：升序variables的异或等于parity，length取2..6。
 * 调用者可枚举禁止奇偶赋值转成CNF后果，不替换原子句。 */
typedef struct {
    int variables[6];
    int8_t length;
    int8_t parity;
} XorShort;

/* 功能：从完整奇偶符号组提取XOR子系统，进行受限GF(2)消元。
 * 输入：f只读；三个数组均有varCount+1项，下标1..n有效。
 *       root_value含已证根赋值（-1未定、0/1）；phase为输入选极性。
 * 输出：1表示XOR子系统严格矛盾；0表示一致，提交RREF单变量事实到
 *       implied及一个线性一致赋值到phase；-1表示没有非平凡XOR，或
 *       超时/资源不足/参数错误。implied先置-1，非0返回不提交事实。
 * 条件：三个数组互不重叠；1<=n<=8192；正有限CPU预算，矩阵<=16MiB。
 *       自由变量沿用phase中的0/1（其它值按1）；phase仅在0返回时修改。
 *       不移除原CNF、不宣称线性一致等于CNF可满足；内部内存自行释放。 */
int XorPreprocess(const Formula *f, const int8_t *root_value,
                  int8_t *phase, int8_t *implied, double budget_ms);

/* 功能：在XorPreprocess相同消元流程中额外输出RREF二元逻辑后果。
 * 输入：f/root_value/phase/implied/budget条件同上；两个关系输出指针非空。
 * 输出：返回值同XorPreprocess；只有成功0才交付relations/count，
 *       调用者free(*relations)，其它返回为NULL/0且implied全-1。
 * 条件：关系仅来自恰含两个变元的RREF行，最多n条；根赋值必须已证。
 *       parity=0可追加(-x或y)、(x或-y)，parity=1可追加(x或y)、(-x或-y)。 */
int XorPreprocessRelations(const Formula *f, const int8_t *root_value,
                           int8_t *phase, int8_t *implied,
                           XorBinary **relations, size_t *relation_count,
                           double budget_ms);

/* 功能：在相同预处理流程中输出一致RREF的宽度2..6短XOR逻辑后果。
 * 输入：基本参数同XorPreprocess；short_rows/short_count均须非空。
 * 输出：成功0交付新分配数组（调用者free），其它返回NULL/0且不提交事实。
 * 条件：最多n行，只输出被整行异或证明的RREF行；单变量仍由implied输出。
 *       每行可枚举2^(length-1)个不满足parity的赋值，作为禁止子句追加。 */
int XorPreprocessShortRelations(const Formula *f, const int8_t *root_value,
                                int8_t *phase, int8_t *implied,
                                XorShort **short_rows, size_t *short_count,
                                double budget_ms);

/* 功能：在临时假设下求解严格提取的线性子系统，明确区别于根层事实接口。
 * 输入：assumptions有n+1项，-1未定、0/1为本次临时假设；其它条件同上。
 * 输出：0时implied仅在这些假设下成立，并给出条件线性一致phase；
 *       1仅证明“原CNF与当前假设”冲突，不证明原CNF全局UNSAT；-1安全跳过。
 * 条件：调用者必须用负假设（或能推出这些假设的负决策）作条件保护，
 *       形成合法原因/冲突子句再交CDCL；禁止把这些implied直接当根事实。 */
int XorUnderAssumptions(const Formula *f, const int8_t *assumptions,
                        int8_t *phase, int8_t *implied, double budget_ms);

/* 功能：额外交付一致基础RREF矩阵供缓存和后续条件传播使用。
 * 输入：基本参数同根事实接口；rows/row_count/words均非空。
 * 输出：成功0时rows为新分配的连续矩阵，调用者free；每行words个uint64_t，
 *       原变元v在位v-1，右端位n，行按主元升序。失败1/-1为NULL/0/0。
 * 条件：矩阵由原完整XOR组、原单位及已证根事实构成；事实/phase语义不变。
 *       后续临时赋值必须在条件传播器中保持正确的原因来源。 */
int XorPreprocessMatrix(const Formula *f, const int8_t *root_value,
                        int8_t *phase, int8_t *implied,
                        uint64_t **rows, size_t *row_count, size_t *words,
                        double budget_ms);

/* 功能：标记严格完整XOR组之外的非单位原子句所涉及的边界变元。
 * 输入：f只读，boundary有n+1项；budget_ms为正有限CPU毫秒预算。
 * 输出：成功0时boundary[v]为0/1；未被完整组覆盖且非规范化单位的
 *       原子句中的变元标1。失败-1时boundary全1，保守保留全部变元。
 * 条件：与矩阵提取使用完全相同的符号组判据，不改变或删除原子句；
 *       仅输出结构标记，不返回SAT/UNSAT或假设非边界变元可以无条件丢弃。 */
int XorBoundaryVariables(const Formula *f, int8_t *boundary, double budget_ms);

/* 功能：用已证单位/二元XOR作等价替换，交替原CNF单位传播与严格XOR消元至闭包。
 * 输入：条件同根事实接口；原CNF只读，预算覆盖整个闭包，不是每轮重置。
 * 输出：0提交原变量编号的全部固定事实、等价代表关系及一致phase；
 *       1表示已证化简空子句/线性矛盾；-1安全跳过/资源失败/超时不提交结果。
 * 条件：只有包含非平凡完整XOR的原公式才启用；不删除或生成原CNF文件。
 *       等价关系数组由调用者free，最多n条；phase只保证线性/已证事实一致，
 *       最终SAT仍须对保留的完整原CNF进行DPLL/CDCL搜索并验证模型。 */
int XorPreprocessClosure(const Formula *f, const int8_t *root_value,
                         int8_t *phase, int8_t *implied,
                         XorBinary **relations, size_t *relation_count,
                         double budget_ms);

#endif
