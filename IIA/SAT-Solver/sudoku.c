#include <stdio.h>
#include <stdlib.h>
#include "sudoku.h"
#include <stdarg.h>
#include <string.h>
/*星形9格的格子下标 (0..80) , 任务书给定位置(2,5)(3,3)(3,7)(5,2)(5,5)(5,8)(7,3)(7,7)(8,5)*/
static const int g_star[9] = {13, 20, 24, 37, 40, 43, 56, 60, 67};

/* 功能：编码“第i行第j列填k”的布尔变元。
 * 输入：i、j、k均取1..9。
 * 输出：(i-1)*81+(j-1)*9+k，范围1..729；不修改状态。 */
static int Var(int i, int j, int k) {
    return (i - 1) * 81 + (j - 1) * 9 + k;
}

/* 功能：从以0结束的int文字列表向公式追加一条子句。
 * 输入：f为可修改公式；first及后续可变参数须有结束0。
 * 输出：无返回值；新链表结点归f所有，计数由SudokuToCnf最后回填。
 * 条件：内部调用须保证文字范围正确且内存分配成功。 */
static void AddClause(Formula *f, int first, ...) 
{
    ClauseNode *c = (ClauseNode *)malloc(sizeof(ClauseNode));
    c->head = NULL;
    c->size = 0;
    c->next = NULL;
    /*尾插：走到链表末尾挂上*/
    if (f->head == NULL) f->head = c;
    else {
        ClauseNode *t = f->head;
        while (t->next) t = t->next;
        t->next = c;
    }
    /*解析可变参数：从头到va_arg取文字，0为结束标记*/
    va_list ap;
    va_start(ap, first);
    int lit = first;
    while (lit != 0) {
        LiteralNode *node = (LiteralNode *)malloc(sizeof(LiteralNode));
        node->literal = lit;
        node->next = NULL;
        if (c->head == NULL) c->head = node;
        else {
            LiteralNode *t2 = c->head;
            while (t2->next) t2 = t2->next;
            t2->next = node;
        }
        c->size++;
        lit = va_arg(ap, int);
    }
    va_end(ap);
}

/* 功能：按文件顺序读取指定星形数独格局。
 * 输入：filename为路径；puzzleNo为从1开始的局号。
 * 输出：找到时返回Sudoku*，文件打不开或局数不足时NULL；调用者free。
 * 条件：格局前81字符须为点或1..9，当前实现要求分配成功。 */
Sudoku *LoadSudoku(const char *filename, int puzzleNo)
{
    FILE *fp = fopen(filename, "r");
    if (!fp) {
        printf("ERROR:无法打开数独格局文件 %s\n", filename);
        return NULL;
    }
    char line[256];
    Sudoku *s = NULL;
    int cur = 0;
    while (fgets(line, sizeof(line), fp)) {
        if (line[0] == '/' || line[0] == '\n' || line[0] == '\r') continue; /*注释行/空行*/
        if (strlen(line) < 81) continue; /*不是81字符的行不是格局行*/
        s = (Sudoku *)malloc(sizeof(Sudoku));
        s->clues = 0;
        for (int idx = 0; idx < 81; idx++) {
            char ch = line[idx];
            if (ch == '.') {s->grid[idx] = 0; }
            else if (ch >= '1' && ch <= '9') {
                s->grid[idx] = ch - '0';
                s->clues++;
            } else break; /*异常字符，本行作废*/
            if (idx == 80) { /*81个字符都合法——找到一句*/
                cur++;
                if (cur == puzzleNo) { fclose(fp); return s;}
                free(s); s = NULL;
            }
        }
    } 
    fclose(fp);
    free(s); /*走到了文件尾页眉数够puzzleNo局*/
    printf("ERROR:格局文件只有%d局， 没有%d局\n", cur, puzzleNo);
    return NULL;
}

/* 功能：为一组九格追加每个数字恰出现一次的CNF约束。
 * 输入：f为可修改公式；cells含九个互异下标，范围0..80。
 * 输出：无返回值；追加333条子句，结点归f所有。
 * 条件：内部调用要求内存分配成功，公式数量最后统一回填。 */
static void AddGroupConstraints(Formula *f, const int cells[9])
{
    /*每个数字k:9格中至少一格填k(长子句)+两两不能同时填k(双子句)*/
    for (int k = 1; k <= 9; k++) {
        int lits[10], n = 0;
        for (int a = 0; a < 9; a++) {
            int idx = cells[a];
            int i = idx / 9 + 1, j = idx % 9 + 1; /*下标反算行列*/
            lits[n++] = Var(i, j, k);
        }
        lits[n] = 0;
        AddClause(f, lits[0], lits[1], lits[2], lits[3], lits[4], lits[5], lits[6], lits[7], lits[8], 0);
        /*两两配对：a<b,不能同时填k*/
        for (int a = 0; a < 9; a++) 
            for(int b = a + 1; b < 9; b++) {
                int iA = cells[a] / 9 + 1, jA = cells[a] % 9 + 1;
                int iB = cells[b] / 9 + 1, jB = cells[b] % 9 + 1;
                AddClause(f, -Var(iA,jA,k), -Var(iB, jB, k), 0);     
            }
    }                              
}

/* 功能：生成格、行、列、宫、星形及已有数字的CNF约束。
 * 输入：s为有效81格棋盘，空格0、非空格1..9。
 * 输出：729变元、12321加非空格数条子句的新公式；调用者销毁。
 * 条件：不修改s，当前构造实现要求内存分配成功。 */
Formula *SudokuToCnf(const Sudoku *s) 
{
    Formula *f = (Formula *)malloc(sizeof(Formula));
    f->head = NULL;
    f->varCount = 729;
    f->clauseCount = 0; /*边生成边数，最后回填*/

    /*一·格约束：每格至少一个数字 + 至多一个数字*/ 
    for (int idx = 0; idx < 81; idx++) {
        int i = idx / 9 + 1, j = idx % 9 + 1;
        AddClause(f, Var(i, j, 1), Var(i, j, 2), Var(i, j, 3), Var(i, j, 4), Var(i, j, 5), Var(i, j, 6), Var(i, j, 7), Var(i, j, 8), Var(i, j, 9), 0);
        for (int k1 = 1; k1 <= 9; k1++) 
            for (int k2 = k1 + 1; k2 <= 9; k2++) 
                AddClause(f, -Var(i, j, k1), -Var(i, j, k2), 0);
    }

    /*二·行约束：每行的9个格子*/
    for (int i = 1; i <= 9; i++) {
        int cells[9];
        for (int j = 1; j <= 9; j++) cells[j-1] = (i - 1) * 9 + (j - 1);
        AddGroupConstraints(f, cells);
    }

    /*三·列约束：每列的9个格子*/
    for (int j = 1; j <= 9; j++) {
        int cells[9];
        for (int i = 1; i <= 9; i++) cells[i-1] = (i - 1) * 9 + (j - 1);
        AddGroupConstraints(f, cells);
    }

    /*四·宫约束：9个3*3宫，宫号从左上角扫起*/
    for (int box = 0; box < 9; box++) {
        int cells[9], n = 0;
        int boxR = box / 3, boxC = box % 3; /*宫的行列基(0..2)*/
        for (int r = 0; r < 3; r++)
            for (int c = 0; c < 3; c++)
                cells[n++] = (boxR * 3 + r) * 9 + (boxC * 3 + c);
        AddGroupConstraints(f, cells);
    }

    /*五·星形约束：星形9格当作一个"组"处理*/
    AddGroupConstraints(f, g_star);

    /*六·提示数：已填的格子生成单子句*/
    for (int idx = 0; idx < 81; idx++) {
        if (s->grid[idx] != 0) {
            int i = idx / 9 + 1, j = idx % 9 + 1;
            AddClause(f, Var(i, j, s->grid[idx]), 0);
        }
    } 

    /*回填子句总数*/
    int cnt = 0;
    for (ClauseNode *c = f->head; c; c = c->next) cnt++;
    f->clauseCount = cnt;
    return f;
}

/* 功能：把数独SAT模型中的真变元译为数字，只填写原空格。
 * 输入：s为有效棋盘；assign含下标1..729的满足赋值；varCount应为729。
 * 输出：变元数正确返回0并更新s，错误返回-1；不修改assign。
 * 条件：本函数不单独验证模型完整性，调用者需另行校验棋盘规则。 */
int FillSudokuFromAssign(Sudoku *s, const int *assign, int varCount)
{
    if (varCount != 729) return -1;
    for (int i = 1; i <= 9; i++)
        for (int j = 1; j <= 9; j++) {
            if (s->grid[(i-1)*9 + (j-1)] != 0) continue; /*提示数不动*/
            for (int k = 1; k <= 9; k++)
                if (assign[Var(i, j, k)] == 1) {
                    s->grid[(i-1)*9 + (j-1)] = k;
                    break;
                }
        }
    return 0;
}
