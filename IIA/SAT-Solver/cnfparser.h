#ifndef CNFPARSER_H
#define CNFPARSER_H

/* ============================================================
 * cnfparser.h —— CNF 公式存储结构与解析模块
 * 物理结构：公式 = 子句链表；子句 = 文字链表（任务书图2.6方案）
 * ============================================================ */

/* 文字结点：literal 为正表示正文字，为负表示负文字 */
typedef struct LiteralNode {
    int literal;
    struct LiteralNode *next;
} LiteralNode;

/* 子句结点：一条子句即一个文字链表 */
typedef struct ClauseNode {
    LiteralNode *head;      /* 文字链表头 */
    int size;               /* 子句中文字个数 */
    struct ClauseNode *next;
} ClauseNode;

/* 公式（子句集） */
typedef struct {
    ClauseNode *head;       /* 子句链表头 */
    int varCount;           /* 布尔变元个数（p 行声明） */
    int clauseCount;        /* 实际子句数；解析器兼容p行数量不符并回填 */
} Formula;

/* 功能：严格解析DIMACS CNF，建立内部链表并回填实际子句数。
 * 输入：filename为文件路径；p行子句数量不符时兼容警告。
 * 输出：成功返回Formula*，失败NULL；调用者用DestroyFormula释放。 */
Formula *ParseCnfFile(const char *filename);

/* 功能：销毁公式及全部链表结点。
 * 输入：f为本模块创建的公式或NULL。
 * 输出：无返回值；非NULL公式及其结点失效。 */
void DestroyFormula(Formula *f);

/* 功能：深拷贝公式，不修改src。
 * 输入：src为合法只读公式或NULL。
 * 输出：独立公式或NULL；调用者用DestroyFormula释放返回值。 */
Formula *CopyFormula(const Formula *src);

/* 功能：打印元数据及每条子句，供人工验证解析结果。
 * 输入：f为只读公式或NULL。
 * 输出：写stdout，无返回值；NULL不输出且不修改公式。 */
void PrintFormula(const Formula *f);

#endif
