#ifndef SUDOKU_H
#define SUDOKU_H

#include "cnfparser.h"
/* g_star 由 sudoku.c 内部 static 定义 */
/*星形数独格局：81个格子，0表示空格，1-9表示提示数*/
typedef struct {
    int grid[81]; /*下标 = (row - 1) * 9 + col - 1, row comes first*/
    int clues; /*加载时提示数个数；游戏填写不改变这项初始统计*/
} Sudoku;

/* 功能：按文件顺序读取一局星形数独。
 * 输入：filename为格局路径，puzzleNo从1开始。
 * 输出：找到返回Sudoku*，打开失败或局数不足返回NULL；调用者free。
 * 条件：前81字符为点或1..9，当前实现要求内存分配成功。 */
Sudoku *LoadSudoku(const char *filename, int puzzleNo);

/* 功能：把星形数独归约为格/行/列/宫/星形约束及已有数字子句。
 * 输入：s为有效81格棋盘，空格0、非空格1..9；不修改s。
 * 输出：729变元、12321加非空格数条子句的公式，调用者用DestroyFormula释放。
 * 条件：当前构造实现要求内存分配成功。 */
Formula *SudokuToCnf(const Sudoku *s);

/* 功能：把SAT赋值译回棋盘，只填写原空格。
 * 输入：s为有效棋盘，assign为满足赋值（下标1..729），varCount应为729。
 * 输出：变元数正确0并更新s，错误-1；不修改assign。
 * 条件：不独立验证模型完整性，调用者需校验译出的棋盘规则。 */
int FillSudokuFromAssign(Sudoku *s, const int *assign, int varCount);

#endif
