#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <limits.h>
#include "solver.h"
#include "phaseheuristic.h"
#include "xorpreprocess.h"
#include "linearpropagation.h"

/* ============================================================
 * solver.c —— CDCL 求解引擎
 * ============================================================
 * 本实现使用双观察文字传播、VSIDS二叉堆、相位保存、
 * 1-UIP冲突学习、原因图最小化和非顺序回跳。重启使用完整Luby
 * 序列，每项乘100作为冲突预算；根层按LBD删除部分学习子句。
 * 与基本DPLL共用Dpll/DpllLimit接口，实际算法由链接文件决定。
 * ============================================================ */

/* ---------- 引擎数据结构 ---------- */

/*非空子句观察位在lits前两格；单文字双写并只挂一个观察位，空子句无观察位。
 * 原子句文字借用litPool，学习子句文字独立分配；学习子句追加在数组尾部。 */
typedef struct {
    int *lits;
    int size;
    int learnt;    /* 1=学习子句 */
    int lbd;       /* LBD(glue)：文字涉及的不同决策层个数，越小越好 */
    int deleted;   /* 削减时置1：watch已摘除、lits已释放 */
} EClause;

/* 二元子句用负的编号+1标记；blocker缓存另一观察文字。
 * blocker为真时无需读取子句，二元项可直接传播另一端。 */
typedef struct { int clause; int blocker; } Watch;

typedef struct {
    EClause *clauses;      /*子句数组(原公式+学习子句)*/
    int clauseCount;       /*当前子句总数(会增长)*/
    int clauseCap;         /*子句数组容量*/
    int varCount;
    int *litPool;          /*原公式文字池(整块,子句lits指向偏移)*/
    int8_t *value;         /*变元值: -1未定 0假 1真*/

    int *level;            /*变元被赋值时的决策层*/
    int *reason;           /*推导该变元的子句号(决策变元=-1)*/
    int8_t *phase;         /*phase saving：下次优先尝试的极性*/

    Watch **watchList;     /*clause的绝对值为子句号+1，0为结束符*/
    int *watchCap;         /*watchList[i]已分配容量*/
    int *watchSize;        /*当前有效项数，追加无需重新扫描结束0*/

    int *trail;            /*赋值栈(按时间序)*/
    int trailTop;
    int *levelMark;        /*levelMark[lv]=第lv层决策前的trailTop*/

    double *act;           /*VSIDS活动度*/
    double varInc;         /*活动度增量(指数放大,代替逐元素衰减)*/
    int *heap;             /*按活动度排序的未赋值变元二叉堆*/
    int *heapPos;          /*变元在堆中的位置，-1表示已赋值或已被决策取出*/
    int heapSize;
    int heapCap;

    long conflicts;
    int learntCount;
    int origClauseCount;
    int conflictClause;
    int curLevel;
    int phaseSeedTried;    /*局部搜索仅为决策极性提供一次有界引导*/
    int linearActive;     /*原CNF含已严格识别的非平凡XOR子系统*/
    LinearContext *linear; /*缓存方程和带来源的条件消元工作区*/
    int8_t *decisionBoundary; /*优先决策非线性接口的等价代表*/
    int boundarySeeded;

    /*重启: 完整Luby序列×100冲突预算，达到阈值后回到层0*/
    long restartLimit;
    unsigned long lubyIdx;
    /*LBD削减: 冲突数越过阈值且在根层时削减, 阈值每次放宽约1/3*/
    long nextReduce;
    long reduceInc;

    /*冲突分析工作缓冲: 建库时按变元数一次分配、全程复用*/
    int *anaBufA;
    unsigned char *seen;  /*本次冲突分析已访问的变元*/
    unsigned char *minState; /*学习子句最小化DFS缓存，按冲突清空*/
    int *learntBuf;
    int anaCap;
    int anaLbd;            /*最近一次AnalyzeConflict得到的LBD*/
    int *lbdFlags;         /*算LBD时标记某个决策层是否出现过*/
    int *lbdList;          /*本次分析涉及的决策层清单,事后清标记*/
} Engine;

/* 功能：把正负文字编码为观察表下标。
 * 输入：lit为已验证的非零文字，绝对值在引擎变元范围内。
 * 输出：正文字2*lit，负文字2*abs(lit)+1；不改变状态。 */
static int EncLit(int lit) { return lit > 0 ? lit * 2 : (-lit) * 2 + 1; }

/* 功能：查询文字在当前赋值下的真值。
 * 输入：e为有效引擎，lit为范围内非零文字。
 * 输出：-1未定、0假、1真；不修改引擎。 */
static int LitVal(const Engine *e, int lit)
{
    int v = lit > 0 ? lit : -lit;
    int val = e->value[v];
    return lit > 0 ? val : (val == -1 ? -1 : 1 - val);
}

/* ---------- VSIDS 二叉堆 ---------- */
/* 功能：将堆中指定元素向上调整以恢复活动度最大堆。
 * 输入：e为有效引擎，i为有效堆下标，除该元素外堆关系已成立。
 * 输出：无返回值；原位更新heap及heapPos。 */
static void HeapSiftUp(Engine *e, int i)
{
    int var = e->heap[i];
    while (i > 0) {
        int parent = (i - 1) / 2;
        if (e->act[e->heap[parent]] >= e->act[var]) break;
        e->heap[i] = e->heap[parent];
        e->heapPos[e->heap[parent]] = i;
        i = parent;
    }
    e->heap[i] = var;
    e->heapPos[var] = i;
}

/* 功能：将堆中指定元素向下调整以恢复活动度最大堆。
 * 输入：e为有效引擎，i为有效堆下标，子树堆关系已成立。
 * 输出：无返回值；原位更新heap及heapPos。 */
static void HeapSiftDown(Engine *e, int i)
{
    int var = e->heap[i];
    for (;;) {
        int left = i * 2 + 1;
        if (left >= e->heapSize) break;
        int child = left;
        if (left + 1 < e->heapSize &&
            e->act[e->heap[left + 1]] > e->act[e->heap[left]])
            child = left + 1;
        if (e->act[var] >= e->act[e->heap[child]]) break;
        e->heap[i] = e->heap[child];
        e->heapPos[e->heap[child]] = i;
        i = child;
    }
    e->heap[i] = var;
    e->heapPos[var] = i;
}

/* 功能：把未在堆中的变元加入活动度堆。
 * 输入：e为有效引擎，var为范围内变元。
 * 输出：无返回值；更新堆及位置，已在堆时不重复添加。
 * 条件：扩容内存归e所有，当前实现要求分配成功。 */
static void HeapInsert(Engine *e, int var)
{
    if (e->heapPos[var] >= 0) return;
    if (e->heapSize >= e->heapCap) {
        e->heapCap *= 2;
        e->heap = (int *)realloc(e->heap, e->heapCap * sizeof(int));
    }
    e->heap[e->heapSize] = var;
    e->heapPos[var] = e->heapSize;
    e->heapSize++;
    HeapSiftUp(e, e->heapSize - 1);
}

/* 功能：从堆移除指定变元并恢复堆关系。
 * 输入：e为有效引擎，var为范围内变元。
 * 输出：无返回值；不在堆时不操作，否则heapPos[var]置-1。 */
static void HeapRemove(Engine *e, int var)
{
    int pos = e->heapPos[var];
    if (pos < 0) return;
    e->heapPos[var] = -1;
    e->heapSize--;
    if (pos == e->heapSize) return;
    e->heap[pos] = e->heap[e->heapSize];
    e->heapPos[e->heap[pos]] = pos;
    HeapSiftDown(e, pos);
    HeapSiftUp(e, pos);
}

/* 功能：变元活动度增加后更新其堆位置。
 * 输入：e为有效引擎，var为刚增加活动度的范围内变元。
 * 输出：无返回值；在堆时向上调整，不在堆时不操作。 */
static void HeapIncrease(Engine *e, int var)
{
    int pos = e->heapPos[var];
    if (pos >= 0) HeapSiftUp(e, pos);
}

/* 功能：取出活动度最大的未赋值变元。
 * 输入：e的堆和heapPos保持一致。
 * 输出：变元号或0（无候选）；取出元素不再属于堆。 */
static int HeapPop(Engine *e)
{
    while (e->heapSize > 0) {
        int var = e->heap[0];
        HeapRemove(e, var);
        if (e->value[var] == -1) return var;
    }
    return 0;
}

/* 功能：增加指定变元活动度，过大时等比例缩放并更新堆。
 * 输入：e为有效引擎，v为范围内变元。
 * 输出：无返回值；原位更新活动度、增量和堆位置。 */
static void VarBump(Engine *e, int v)
{
    e->act[v] += e->varInc;
    if (e->act[v] > 1e100) {
        for (int i = 1; i <= e->varCount; i++) e->act[i] *= 1e-100;
        e->varInc *= 1e-100;
    }
    HeapIncrease(e, v);
}

/* 功能：放大后续活动度增量，实现相对衰减。
 * 输入：e为有效引擎。
 * 输出：无返回值；varInc乘1/0.95，不逐项修改现有活动度。 */
static void VarDecay(Engine *e)
{
    e->varInc *= (1.0 / 0.95);
}

/* 功能：记录变元赋值、层号、原因和相位，追加trail并移出堆。
 * 输入：var尚未赋值，val为0/1，lv合法，reason为子句号或-1。
 * 输出：无返回值；上述状态原位更新，trail容量须足够。 */
static void PushAssign(Engine *e, int var, int val, int lv, int reason)
{
    e->value[var] = (int8_t)val;
    e->level[var] = lv;
    e->reason[var] = reason;
    e->phase[var] = (int8_t)val;
    e->trail[e->trailTop++] = var;
    HeapRemove(e, var);
}

/* 功能：撤销单个变元赋值并重新加入决策堆。
 * 输入：e为有效引擎，var为待撤销的范围内变元。
 * 输出：无返回值；value和reason清空，保留相位，trail由调用者回退。 */
static void Unassign(Engine *e, int var)
{
    e->value[var] = -1;
    e->reason[var] = -1;
    HeapInsert(e, var);
}

/* ---------- 构建 ---------- */
/* 功能：从链表公式构建CDCL数组、观察表和工作缓冲。
 * 输入：f为合法公式，文字范围及int容量边界已验证。
 * 输出：拥有内部数组的新引擎；不修改f，调用者用DestroyEngine释放。
 * 条件：当前实现要求内存分配成功，搜索前须设置origClauseCount。 */
static Engine *BuildEngine(const Formula *f)
{
    Engine *e = (Engine *)calloc(1, sizeof(Engine));
    e->varCount = f->varCount;

    long totalLits = 0, totalClauses = 0;
    for (ClauseNode *c = f->head; c; c = c->next) {
        /*单文字按双写占2格, 与AddLearnt约定一致, PropagateOne才能安全读lits[1]*/
        totalLits += (c->size == 1) ? 2 : (c->size ? c->size : 1);
        totalClauses++;
    }

    e->litPool = (int *)malloc((totalLits > 0 ? totalLits : 1) * sizeof(int));
    e->clauses = (EClause *)malloc((totalClauses + 1) * sizeof(EClause));
    e->clauseCap = (int)totalClauses + 1;
    e->clauseCount = 0;

    int litIdx = 0;
    for (ClauseNode *c = f->head; c; c = c->next) {
        EClause *ec = &e->clauses[e->clauseCount];
        ec->lits = &e->litPool[litIdx];
        ec->learnt = 0;
        ec->lbd = 0;
        ec->deleted = 0;
        if (c->size == 0) {
            /*空子句: 留size=0, 初始化阶段直接判UNSAT*/
            ec->size = 0;
            litIdx += 1;
        } else if (c->size == 1) {
            int lit = c->head->literal;
            e->litPool[litIdx] = lit;
            e->litPool[litIdx + 1] = lit;
            ec->size = 2;
            litIdx += 2;
        } else {
            ec->size = c->size;
            int k = 0;
            for (LiteralNode *l = c->head; l; l = l->next)
                e->litPool[litIdx + (k++)] = l->literal;
            litIdx += c->size;
        }
        e->clauseCount++;
    }

    int nvars = f->varCount;
    int encMax = 2 * nvars + 2;
    e->value = (int8_t *)malloc((nvars + 1) * sizeof(int8_t));
    e->level = (int *)calloc(nvars + 1, sizeof(int));
    e->reason = (int *)malloc((nvars + 1) * sizeof(int));
    e->phase = (int8_t *)malloc((nvars + 1) * sizeof(int8_t));
    for (int v = 1; v <= nvars; v++) {
        e->value[v] = -1;
        e->reason[v] = -1;
        e->phase[v] = 1; /*默认正极性*/
    }

    e->watchList = (Watch **)calloc(encMax, sizeof(Watch *));
    e->watchCap = (int *)calloc(encMax, sizeof(int));
    e->watchSize = (int *)calloc(encMax, sizeof(int));
    int *watchCnt = (int *)calloc(encMax, sizeof(int));
    for (int ci = 0; ci < e->clauseCount; ci++) {
        int sz = e->clauses[ci].size;
        if (sz == 0) continue;
        /*双写单子句(size=2且两文字相同)只挂1个观察位*/
        int wLimit = (sz == 2 && e->clauses[ci].lits[0] == e->clauses[ci].lits[1]) ? 1 : 2;
        if (sz == 1) wLimit = 1;
        for (int w = 0; w < wLimit; w++)
            watchCnt[EncLit(e->clauses[ci].lits[w])]++;
    }
    for (int enc = 0; enc < encMax; enc++) {
        if (watchCnt[enc] == 0) continue;
        int cap = watchCnt[enc] + 1;
        e->watchList[enc] = (Watch *)malloc(cap * sizeof(Watch));
        e->watchList[enc][0].clause = 0;
        e->watchCap[enc] = cap;
        watchCnt[enc] = 0;
    }
    for (int ci = 0; ci < e->clauseCount; ci++) {
        int sz = e->clauses[ci].size;
        if (sz == 0) continue;
        int wLimit = (sz == 2 && e->clauses[ci].lits[0] == e->clauses[ci].lits[1]) ? 1 : 2;
        if (sz == 1) wLimit = 1;
        for (int w = 0; w < wLimit; w++) {
            int enc = EncLit(e->clauses[ci].lits[w]);
            Watch *watch = &e->watchList[enc][watchCnt[enc]];
            watch->clause = (sz == 2 && wLimit == 2) ? -(ci + 1) : ci + 1;
            watch->blocker = e->clauses[ci].lits[1 - w];
            e->watchList[enc][watchCnt[enc] + 1].clause = 0;
            watchCnt[enc]++;
        }
    }
    for (int enc = 0; enc < encMax; enc++) e->watchSize[enc] = watchCnt[enc];
    free(watchCnt);

    e->trail = (int *)malloc((nvars + 2) * sizeof(int));
    e->trailTop = 0;
    e->levelMark = (int *)malloc((nvars + 2) * sizeof(int));
    e->act = (double *)calloc(nvars + 1, sizeof(double));
    e->varInc = 1.0;
    for (int v = 1; v <= nvars; v++) e->act[v] = 1.0;

    e->heapCap = nvars + 2;
    e->heap = (int *)malloc(e->heapCap * sizeof(int));
    e->heapPos = (int *)malloc((nvars + 1) * sizeof(int));
    for (int v = 1; v <= nvars; v++) e->heapPos[v] = -1;
    e->heapSize = 0;
    for (int v = 1; v <= nvars; v++) HeapInsert(e, v);

    e->conflicts = 0;
    e->learntCount = 0;
    e->curLevel = 0;
    e->conflictClause = -1;
    e->restartLimit = 100;
    e->lubyIdx = 1;
    e->nextReduce = 4000;
    e->reduceInc = 4000;

    e->anaCap = 2 * nvars + 4;
    e->anaBufA = (int *)malloc(e->anaCap * sizeof(int));
    e->seen = (unsigned char *)calloc(nvars + 1, sizeof(unsigned char));
    e->minState = (unsigned char *)calloc(nvars + 1, sizeof(unsigned char));
    e->learntBuf = (int *)malloc(e->anaCap * sizeof(int));
    e->anaLbd = 0;
    e->lbdFlags = (int *)calloc(nvars + 2, sizeof(int));
    e->lbdList = (int *)malloc((nvars + 2) * sizeof(int));
    return e;
}

/* 功能：释放引擎文字池、学习子句及全部工作缓冲。
 * 输入：e为NULL或已设置origClauseCount的有效引擎。
 * 输出：无返回值；引擎及内部指针失效，外部公式不受影响。 */
static void DestroyEngine(Engine *e)
{
    if (!e) return;
    for (int ci = e->origClauseCount; ci < e->clauseCount; ci++)
        if (e->clauses[ci].lits) free(e->clauses[ci].lits);
    DestroyLinearContext(e->linear);
    free(e->decisionBoundary);
    free(e->litPool);
    free(e->clauses);
    free(e->value);
    free(e->level);
    free(e->reason);
    free(e->phase);
    int encMax = 2 * e->varCount + 2;
    for (int enc = 0; enc < encMax; enc++) free(e->watchList[enc]);
    free(e->watchList);
    free(e->watchCap);
    free(e->watchSize);
    free(e->trail);
    free(e->levelMark);
    free(e->act);
    free(e->heap);
    free(e->heapPos);
    free(e->anaBufA);
    free(e->seen);
    free(e->minState);
    free(e->learntBuf);
    free(e->lbdFlags);
    free(e->lbdList);
    free(e);
}

/* ---------- watch名单追加/摘除 ---------- */
/* 功能：把子句加入指定文字的观察名单。
 * 输入：e有效，enc为编码下标，ci为有效子句号，blocker是另一文字。
 * 输出：无返回值；记录子句编号及blocker，clause=0结尾，内存归e。
 * 条件：调用者维护观察关系，当前实现要求分配成功。 */
static void AddWatch(Engine *e, int enc, int ci, int blocker)
{
    Watch *nl = e->watchList[enc];
    if (!nl) {
        int cap = 8;
        nl = (Watch *)malloc(cap * sizeof(Watch));
        nl[0].clause = 0;
        e->watchList[enc] = nl;
        e->watchCap[enc] = cap;
    }
    int len = e->watchSize[enc];
    if (len + 2 > e->watchCap[enc]) {
        e->watchCap[enc] *= 2;
        nl = (Watch *)realloc(nl, e->watchCap[enc] * sizeof(Watch));
        e->watchList[enc] = nl;
    }
    EClause *clause = &e->clauses[ci];
    nl[len].clause = (clause->size == 2 && clause->lits[0] != clause->lits[1])
                    ? -(ci + 1) : ci + 1;
    nl[len].blocker = blocker;
    nl[len + 1].clause = 0;
    e->watchSize[enc] = len + 1;
}

/* 功能：从指定文字的观察名单移除子句。
 * 输入：e有效，enc为编码下标，ci为待移除子句号。
 * 输出：无返回值；原位压缩名单并保留结束0，不释放子句。 */
static void RemoveWatch(Engine *e, int enc, int ci)
{
    Watch *nl = e->watchList[enc];
    if (!nl) return;
    int n = 0;
    for (int i = 0; i < e->watchSize[enc]; i++)
        if (nl[i].clause != ci + 1 && nl[i].clause != -(ci + 1)) nl[n++] = nl[i];
    nl[n].clause = 0;
    e->watchSize[enc] = n;
}

/* 功能：判断子句是否仍是当前trail中某个赋值的原因。
 * 输入：e为只读引擎，ci为待检查子句号。
 * 输出：被锁定1，否则0；锁定子句不能被削减。 */
static int ClauseLocked(const Engine *e, int ci)
{
    for (int t = 0; t < e->trailTop; t++)
        if (e->reason[e->trail[t]] == ci) return 1;
    return 0;
}

/* ---------- watch传播 ---------- */
/* 功能：处理刚变假的观察文字，换观察位或推导单位赋值。
 * 输入：e为有效引擎，falseLit当前为假；观察表关系有效。
 * 输出：冲突1并记录冲突子句，否则0；原位更新观察表和trail。 */
static int PropagateOne(Engine *e, int falseLit)
{
    int enc = EncLit(falseLit);
    if (!e->watchList[enc]) return 0;
    Watch *list = e->watchList[enc];
    int count = e->watchSize[enc];
    int n = 0;
    for (int i = 0; i < count; i++) {
        Watch entry = list[i];
        int other = entry.blocker;
        int val = LitVal(e, other);
        if (val == 1) { list[n++] = entry; continue; }
        int ci = entry.clause < 0 ? -entry.clause - 1 : entry.clause - 1;
        /* 二元子句的观察位从不移动，缓存的另一端就是传播目标。 */
        if (entry.clause < 0) {
            list[n++] = entry;
            if (val == -1) {
                PushAssign(e, other > 0 ? other : -other, other > 0 ? 1 : 0,
                           e->curLevel, ci);
                continue;
            }
            memmove(list + n, list + i + 1, (size_t)(count - i - 1) * sizeof(Watch));
            n += count - i - 1;
            list[n].clause = 0;
            e->watchSize[enc] = n;
            e->conflictClause = ci;
            e->conflicts++;
            return 1;
        }
        EClause *c = &e->clauses[ci];
        if (c->deleted) continue;
        int *lits = c->lits;
        int wi;
        if (lits[0] == falseLit) wi = 0;
        else if (c->size >= 2 && lits[1] == falseLit) wi = 1;
        else continue;
        int oi = 1 - wi;
        other = lits[oi];
        entry.blocker = other;
        val = LitVal(e, other);
        if (val == 1) {
            list[n++] = entry;
            continue;
        }
        int found = 0;
        for (int k = 2; k < c->size; k++) {
            if (LitVal(e, lits[k]) != 0) {
                lits[wi] = lits[k];
                lits[k] = falseLit;
                AddWatch(e, EncLit(lits[wi]), ci, other);
                found = 1;
                break;
            }
        }
        if (found) continue;
        list[n++] = entry;
        if (val == 0) {
            memmove(list + n, list + i + 1, (size_t)(count - i - 1) * sizeof(Watch));
            n += count - i - 1;
            list[n].clause = 0;
            e->watchSize[enc] = n;
            e->conflictClause = ci;
            e->conflicts++;
            return 1;
        }
        PushAssign(e, other > 0 ? other : -other, other > 0 ? 1 : 0,
                   e->curLevel, ci);
    }
    list[n].clause = 0;
    e->watchSize[enc] = n;
    return 0;
}

/* 功能：传播trail从from开始的赋值，直到队列耗尽或冲突。
 * 输入：e有效，from取0..trailTop，新增赋值继续进入同一队列。
 * 输出：冲突1，否则0；可原位追加赋值，不接管外部数据。 */
static int Propagate(Engine *e, int from)
{
    while (from < e->trailTop) {
        int var = e->trail[from++];
        int falseLit = e->value[var] == 1 ? -var : var;
        if (PropagateOne(e, falseLit))
            return 1;
    }
    return 0;
}

/* ---------- 1UIP冲突分析 + LBD ---------- */
/* 功能：检查一个学习文字能否由其余学习文字及根层事实归结消去。
 * 输入：e->seen标记本次原学习式中的低层变量；var有当前赋值。
 * 输出：可消去为1，否则0；minState缓存DFS结果，不修改赋值或公式。
 * 条件：原因的前件早于该变量；遇到决策变量或循环保守地不删除。 */
static int LiteralRedundant(Engine *e, int var)
{
    if (e->minState[var]) return e->minState[var] == 1;
    int reason = e->reason[var];
    if (reason < 0) { e->minState[var] = 3; return 0; }
    e->minState[var] = 2;
    EClause *clause = &e->clauses[reason];
    for (int i = 0; i < clause->size; i++) {
        int lit = clause->lits[i];
        int other = lit > 0 ? lit : -lit;
        if (other == var || e->level[other] == 0 || e->seen[other]) continue;
        if (!LiteralRedundant(e, other)) { e->minState[var] = 3; return 0; }
    }
    e->minState[var] = 1;
    return 1;
}

/* 功能：按first-UIP生成断言式，并通过原因图删除可归结的冗余文字。
 * 输入：当前层大于0且conflictClause有效，输出回跳指针非空。
 * 输出：长度、learntBuf、anaLbd及回跳层；异常不变量返回0。
 * 条件：变量标志与工作区归引擎，学习式是原公式的逻辑推论。 */
static int AnalyzeConflict(Engine *e, int *outBackjumpLevel)
{
    int *learnt = e->learntBuf;
    int size = 1, paths = 0, touched = 0;
    int cursor = e->trailTop - 1;
    int pivot = 0, reason = e->conflictClause;

    /* seen避免重复归结式的查找与复制；根层假文字无需再写入学习式。
     * reasons的前件在trail中早于被推导变量，因此逆序访问逐步消去
     * 当前层路径，最后留下的pivot就是first-UIP。 */
    do {
        if (reason < 0 || reason >= e->clauseCount) return 0;
        EClause *clause = &e->clauses[reason];
        for (int i = 0; i < clause->size; i++) {
            int lit = clause->lits[i];
            int var = lit > 0 ? lit : -lit;
            if (var == pivot || e->seen[var] || e->level[var] == 0) continue;
            e->seen[var] = 1;
            e->anaBufA[touched++] = var;
            VarBump(e, var);
            if (e->level[var] == e->curLevel) paths++;
            else learnt[size++] = lit;
        }
        if (paths == 0) return 0;
        while (cursor >= 0 && !e->seen[e->trail[cursor]]) cursor--;
        if (cursor < 0) return 0;
        pivot = e->trail[cursor--];
        e->seen[pivot] = 0;
        paths--;
        reason = e->reason[pivot];
    } while (paths > 0);
    learnt[0] = e->value[pivot] == 1 ? -pivot : pivot;

    /* 原学习式边界保持不变。原因图有严格trail次序，删除的文字
     * 可递归追溯到仍保留的边界或根事实，不会互相循环支撑。 */
    memset(e->minState, 0, ((size_t)e->varCount + 1) * sizeof(unsigned char));
    int kept = 1;
    for (int i = 1; i < size; i++) {
        int var = learnt[i] > 0 ? learnt[i] : -learnt[i];
        if (!LiteralRedundant(e, var)) learnt[kept++] = learnt[i];
    }
    size = kept;

    /* 第1位必须是其余文字中的最高层，否则后续回退可能破坏
     * 双观察文字的传播闭包：回跳时撤销的两端应是这两个观察位。 */
    int second = 1, jump = 0;
    for (int i = 1; i < size; i++) {
        int var = learnt[i] > 0 ? learnt[i] : -learnt[i];
        if (e->level[var] > jump) { jump = e->level[var]; second = i; }
    }
    if (size > 1) {
        int swap = learnt[1]; learnt[1] = learnt[second]; learnt[second] = swap;
    }
    *outBackjumpLevel = jump;

    int lbd = 0;
    for (int i = 0; i < size; i++) {
        int var = learnt[i] > 0 ? learnt[i] : -learnt[i];
        int level = e->level[var];
        if (!e->lbdFlags[level]) {
            e->lbdFlags[level] = 1;
            e->lbdList[lbd++] = level;
        }
    }
    for (int i = 0; i < lbd; i++) e->lbdFlags[e->lbdList[i]] = 0;
    for (int i = 0; i < touched; i++) e->seen[e->anaBufA[i]] = 0;
    e->anaLbd = lbd;
    return size;
}

/* 功能：复制学习子句到引擎并登记观察位。
 * 输入：e有效，lits含sz个范围内文字，sz>=1，anaLbd已计算。
 * 输出：无返回值；增加子句/学习计数，新文字数组归e所有。
 * 条件：单文字双写但只登记一个观察位，当前实现要求分配成功。 */
static void AddLearnt(Engine *e, int *lits, int sz)
{
    if (e->clauseCount >= e->clauseCap) {
        e->clauseCap *= 2;
        e->clauses = (EClause *)realloc(e->clauses, e->clauseCap * sizeof(EClause));
    }
    int ci = e->clauseCount;
    int stored = (sz == 1) ? 2 : sz;
    e->clauses[ci].lits = (int *)malloc(stored * sizeof(int));
    for (int k = 0; k < sz; k++) e->clauses[ci].lits[k] = lits[k];
    if (sz == 1) e->clauses[ci].lits[1] = lits[0];
    e->clauses[ci].size = stored;
    e->clauses[ci].learnt = 1;
    e->clauses[ci].lbd = e->anaLbd;
    e->clauses[ci].deleted = 0;
    int wLimit = (sz == 1) ? 1 : 2;
    for (int w = 0; w < wLimit; w++)
        AddWatch(e, EncLit(e->clauses[ci].lits[w]), ci, e->clauses[ci].lits[1 - w]);
    e->clauseCount++;
    e->learntCount++;
}

typedef struct { int idx; int lbd; int size; } Cand;

/* 功能：为qsort比较学习子句候选，LBD降序、同LBD长度降序。
 * 输入：a/b为有效Cand指针。
 * 输出：负/零/正比较值；不修改候选。 */
static int CompareCandDesc(const void *a, const void *b)
{
    const Cand *ca = (const Cand *)a, *cb = (const Cand *)b;
    if (ca->lbd != cb->lbd) return cb->lbd - ca->lbd;
    return cb->size - ca->size;
}

/* ---------- 基于LBD的学习子句库削减 ---------- */
/* 功能：按LBD及长度排序，删除候选的约三分之一（至少一条）。
 * 输入：e为有效引擎，调用时处于根层。
 * 输出：无返回值；摘观察、释放被删文字并标记deleted，原子句不删。
 * 条件：保留二元、LBD<=2及reason锁定子句；候选缓冲内部释放。 */
static void ReduceLearnts(Engine *e)
{
    Cand *cand = (Cand *)malloc((e->clauseCount + 1) * sizeof(Cand));
    int n = 0;
    for (int i = e->origClauseCount; i < e->clauseCount; i++) {
        EClause *c = &e->clauses[i];
        if (!c->learnt || c->deleted) continue;
        if (c->size <= 2 || c->lbd <= 2) continue;
        if (ClauseLocked(e, i)) continue;
        cand[n].idx = i;
        cand[n].lbd = c->lbd;
        cand[n].size = c->size;
        n++;
    }
    if (n == 0) {
        free(cand);
        return;
    }
    qsort(cand, (size_t)n, sizeof(Cand), CompareCandDesc);
    /*候选按整除取约1/3，非空候选至少删除一条。*/
    int victims = n / 3 > 0 ? n / 3 : 1;
    for (int i = 0; i < victims; i++) {
        int ci = cand[i].idx;
        EClause *c = &e->clauses[ci];
        if (c->deleted || c->size < 2) continue;
        RemoveWatch(e, EncLit(c->lits[0]), ci);
        RemoveWatch(e, EncLit(c->lits[1]), ci);
        free(c->lits);
        c->lits = NULL;
        c->size = 0;
        c->deleted = 1;
    }
    free(cand);
}

/* ---------- 决策 ---------- */
/* 功能：取VSIDS最高活动度的未赋值变元及保存极性。
 * 输入：e有效，polarity为可写输出，堆空时允许线性查找兜底。
 * 输出：候选变元号并写polarity；无候选返回0，极性输出此时不可使用。 */
static int DecideVSIDS(Engine *e, int *polarity)
{
    int v = 0;
    if (e->decisionBoundary) {
        for (int candidate = 1; candidate <= e->varCount; candidate++)
            if (e->decisionBoundary[candidate] && e->value[candidate] < 0 &&
                (!v || e->act[candidate] > e->act[v])) v = candidate;
    }
    if (v) HeapRemove(e, v);
    else v = HeapPop(e);
    if (v == 0) {
        /*堆空兜底: 线性扫一次(不应发生在正常流程)*/
        for (int i = 1; i <= e->varCount; i++)
            if (e->value[i] == -1) { v = i; break; }
        if (v == 0) return 0;
    }
    *polarity = e->phase[v] >= 0 ? e->phase[v] : 1;
    return v;
}

/* 功能：撤销高于目标决策层的赋值并更新当前层。
 * 输入：e及curLevel有效，targetLevel为合法回跳目标。
 * 输出：无返回值；原位回退trail并恢复堆，保留相位。
 * 条件：levelMark[lv]是进入lv层前的trailTop，保留层<=目标的赋值。 */
static void BacktrackTo(Engine *e, int targetLevel, int *curLevel)
{
    if (targetLevel >= *curLevel) {
        *curLevel = targetLevel;
        e->curLevel = targetLevel;
        return;
    }
    int mark = (targetLevel == 0) ? e->levelMark[1] : e->levelMark[targetLevel + 1];
    while (e->trailTop > mark) {
        e->trailTop--;
        Unassign(e, e->trail[e->trailTop]);
    }
    *curLevel = targetLevel;
    e->curLevel = targetLevel;
}

typedef struct { Engine *engine; int conflict; } LinearEmission;

/* 功能：把带来源的线性后果注册为普通CNF原因或冲突子句。
 * 输入：conclusion是推导文字（0表示矛盾），conditions是已赋值文字的否定。
 * 输出：1继续扫描，0遇到冲突停止；新增子句拥有自己的文字副本。
 * 条件：文字来源由条件消元证明；根层事实不需要guard，不能直接用
 *       决策假设宣称全局UNSAT，主循环仍按决策层进行冲突分析。 */
static int EmitLinearClause(void *user, int conclusion, const int *conditions, int count)
{
    LinearEmission *state = (LinearEmission *)user;
    Engine *e = state->engine;
    if (conclusion && LitVal(e, conclusion) == 1) return 1;
    int size = count + (conclusion != 0);
    if (size == 0) {
        e->conflictClause = -1; e->conflicts++; state->conflict = 1; return 0;
    }
    int *clause = e->learntBuf;
    int first = conclusion != 0;
    if (first) clause[0] = conclusion;
    for (int k = 0; k < count; k++) clause[k+first] = conditions[k];
    /* 最高的条件层放在另一观察位，保证回退后的传播闭包。 */
    for (int slot = first; slot < 2 && slot < size; slot++) {
        int best = slot;
        for (int k = slot+1; k < size; k++)
            if (e->level[abs(clause[k])] > e->level[abs(clause[best])]) best = k;
        int swap = clause[slot]; clause[slot] = clause[best]; clause[best] = swap;
    }
    e->anaLbd = size;
    AddLearnt(e, clause, size);
    if (!conclusion || LitVal(e, conclusion) == 0) {
        e->conflictClause = e->clauseCount-1; e->conflicts++;
        state->conflict = 1; return 0;
    }
    PushAssign(e, abs(conclusion), conclusion > 0, e->curLevel, e->clauseCount-1);
    return 1;
}

/* 功能：复用缓存矩阵代入当前赋值，传播有明确来源的线性后果。
 * 输入：e无待传播CNF赋值，budget为条件消元的CPU子预算。
 * 输出：1冲突、2新增赋值、0无结论/跳过；预算停止前的后果仍然有效。
 * 条件：模块只提供逻辑原因，主循环负责回跳和最终SAT/UNSAT判定。 */
static int PropagateLinear(Engine *e, double budget)
{
    int from = e->trailTop;
    LinearEmission state = {e, 0};
    ScanLinearConsequences(e->linear, e->value, e->level, budget, EmitLinearClause, &state);
    if (state.conflict) return 1;
    if (from != e->trailTop) return Propagate(e, from) ? 1 : 2;
    return 0;
}

/* ---------- 主循环 ---------- */
/* 功能：计算从0开始的Luby序列对应的冲突预算，序列为1,1,2,1,1,2,4等。
 * 输入：index为重启序号。
 * 输出：序列项乘100；超过long范围时饱和到LONG_MAX，避免有符号溢出。
 * 条件：纯整数计算，既不使用固定前缀循环，也不分配内存。 */
static long RestartBudget(unsigned long index)
{
    unsigned long length = 1, power = 1;
    while (length <= index) {
        if (length > (ULONG_MAX - 1) / 2) return LONG_MAX;
        length = length * 2 + 1;
        power *= 2;
    }
    while (index != length - 1) {
        length = (length - 1) / 2;
        power /= 2;
        index %= length;
    }
    return power > (unsigned long)LONG_MAX / 100 ? LONG_MAX : (long)power * 100;
}

/* 功能：以CDCL引擎求解，不设置CPU上限。
 * 输入：f为合法只读公式，assign有varCount+1个int（0号不用）。
 * 输出：SATISFIED或UNSATISFIED；SAT写完整模型，接口同DpllLimit。 */
int Dpll(Formula *f, int *assign)
{
    return DpllLimit(f, assign, 0.0);
}

/* 功能：构建CDCL引擎，传播、学习、回跳并在检查点检测CPU限时。
 * 输入：f为合法公式；assign有varCount+1个int；limit_ms非负，0不限时。
 * 输出：SATISFIED/UNSATISFIED/UNKNOWN（超时）；仅SAT写完整模型。
 * 条件：f不修改，内部引擎释放；当前实现要求分配成功；内部计时从
 *       建库前开始，冲突点及每256次主循环查时，不保证硬截止。 */
int DpllLimit(Formula *f, int *assign, double limit_ms)
{
    clock_t t0 = clock();
    Engine *e = BuildEngine(f);
    int timedOut = 0;

    int conflict = 0;
    for (int ci = 0; ci < e->clauseCount && !conflict; ci++) {
        if (e->clauses[ci].size == 0) { /*空子句直接无解*/
            conflict = 1;
            break;
        }
        if (e->clauses[ci].size == 2 && e->clauses[ci].lits[0] == e->clauses[ci].lits[1]) {
            int lit = e->clauses[ci].lits[0];
            if (e->value[lit > 0 ? lit : -lit] == (int8_t)(lit > 0 ? 0 : 1))
                conflict = 1;
            else if (e->value[lit > 0 ? lit : -lit] == -1)
                PushAssign(e, lit > 0 ? lit : -lit, lit > 0 ? 1 : 0, 0, -1);
        }
    }
    e->origClauseCount = e->clauseCount;

    if (!conflict)
        conflict = Propagate(e, 0);

    /* 原CNF保留；闭包只交付已证事实及等价代表关系。 */
    int8_t *implied = (int8_t *)malloc((size_t)e->varCount+1);
    if (implied && !conflict) {
        XorBinary *relations = NULL;
        size_t count = 0;
        double budget = 400.0;
        if (limit_ms > 0.0) {
            double remaining = limit_ms - (double)(clock()-t0)*1000.0/CLOCKS_PER_SEC;
            if (budget > remaining/2.0) budget = remaining/2.0;
        }
        int result = XorPreprocessClosure(f, e->value, e->phase, implied,
                                          &relations, &count, budget);
        if (result == 1) conflict = 1;
        if (result == 0) {
            e->linearActive = 1;
            /* 线性结构启用时，以很小的出现频率打破初始平局；首次
             * 冲突的VSIDS增量仍占主导。重新建堆保持堆不变量。 */
            for (int v = 1; v <= e->varCount; v++) e->act[v] = 0.0;
            for (ClauseNode *clause = f->head; clause; clause = clause->next)
                for (LiteralNode *lit = clause->head; lit; lit = lit->next)
                    e->act[abs(lit->literal)] += 0.0001;
            for (int position = e->heapSize/2-1; position >= 0; position--)
                HeapSiftDown(e, position);
            e->decisionBoundary = (int8_t *)malloc((size_t)e->varCount+1);
            if (e->decisionBoundary) XorBoundaryVariables(f, e->decisionBoundary, 100.0);
            for (size_t i = 0; i < count; i++) {
                int x = relations[i].first, y = relations[i].second;
                int clause[2] = {relations[i].parity ? x : -x, y};
                e->anaLbd = 2; AddLearnt(e, clause, 2);
                clause[0] = -clause[0]; clause[1] = -clause[1]; AddLearnt(e, clause, 2);
                if (e->decisionBoundary && e->decisionBoundary[y]) {
                    e->decisionBoundary[x] = 1; e->decisionBoundary[y] = 0;
                }
            }
            int from = e->trailTop;
            for (int v = 1; v <= e->varCount; v++) {
                if (implied[v] < 0) continue;
                if (e->value[v] >= 0 && e->value[v] != implied[v]) { conflict = 1; break; }
                if (e->value[v] < 0) PushAssign(e, v, implied[v], 0, -1);
            }
            if (!conflict) conflict = Propagate(e, from);
        }
        free(relations);
    }
    free(implied);

    /* 一次缓存原CNF蕴含的方程；搜索中只代入当前赋值并维护来源位集。 */
    if (!conflict && e->linearActive) {
        int8_t *facts = (int8_t *)malloc((size_t)e->varCount+1);
        uint64_t *rows = NULL;
        size_t count = 0, words = 0;
        if (facts) {
            int result = XorPreprocessMatrix(f, e->value, e->phase, facts,
                                             &rows, &count, &words, 100.0);
            if (result == 1) conflict = 1;
            if (result == 0 && rows)
                e->linear = CreateProjectedLinearContext(e->varCount, rows, count, words,
                                                          e->decisionBoundary, e->value, 100.0);
            free(facts);
        }
    }

    int *learntBuf = e->learntBuf;
    int curLevel = 0;
    unsigned long iterations = 0;

    for (;;) {
        /*独立循环计数确保无新冲突的长分支也会检查CPU预算。*/
        if (limit_ms > 0.0 && ((iterations++ & 255u) == 0 || conflict)) {
            double ms = (double)(clock() - t0) * 1000.0 / CLOCKS_PER_SEC;
            if (ms >= limit_ms) { timedOut = 1; break; }
        }

        if (!conflict) {
            if (e->linear && curLevel > 0) {
                double budget = 50.0;
                if (limit_ms > 0.0) {
                    double left = limit_ms - (double)(clock() - t0) * 1000.0 / CLOCKS_PER_SEC;
                    if (budget > left / 2.0) budget = left / 2.0;
                }
                int linear = PropagateLinear(e, budget);
                if (linear) {
                    conflict = linear == 1;
                    if (conflict) {
                        int highest = 0;
                        if (e->conflictClause >= 0) {
                            EClause *clause = &e->clauses[e->conflictClause];
                            for (int k = 0; k < clause->size; k++)
                                if (e->level[abs(clause->lits[k])] > highest)
                                    highest = e->level[abs(clause->lits[k])];
                        }
                        if (highest < curLevel) BacktrackTo(e, highest, &curLevel);
                    }
                    continue;
                }
            }
            /*对三元子句占95%以上、且已经历2000次冲突的公式尝试
             * 一次概率局部搜索。它不替代DPLL，只设置接下来分支的
             * 极性；找不到完整候选也不把公式误判为不满足。 */
            if (!e->phaseSeedTried && e->conflicts >= 2000) {
                e->phaseSeedTried = 1;
                int ternary = 0, total = 0;
                for (ClauseNode *clause = f->head; clause; clause = clause->next) {
                    total++; if (clause->size == 3) ternary++;
                }
                if (total > 0 && (double)ternary / total >= 0.95) {
                    double budget = 1200.0;
                    if (limit_ms > 0.0) {
                        double remaining = limit_ms - (double)(clock() - t0) * 1000.0 / CLOCKS_PER_SEC;
                        if (budget > remaining / 2.0) budget = remaining / 2.0;
                    }
                    BacktrackTo(e, 0, &curLevel);
                    SeedLocalPhases(f, e->value, e->phase, budget);
                }
            }
            /*完整Luby序列逐步增加长周期，避免不断回到短前缀。*/
            if (curLevel > 0 && e->conflicts >= e->restartLimit) {
                BacktrackTo(e, 0, & curLevel);
                long budget = RestartBudget(e->lubyIdx++);
                e->restartLimit = budget > LONG_MAX - e->conflicts
                                  ? LONG_MAX : e->conflicts + budget;
            }
            /*根层执行LBD削减*/
            if (curLevel == 0 && e->conflicts >= e->nextReduce) {
                ReduceLearnts(e);
                e->nextReduce = e->conflicts + e->reduceInc;
                e->reduceInc += e->reduceInc / 3;
            }

            /* 边界已定时，线性扩展只给内部变量极性；随后仍逐步走CNF搜索。 */
            if (e->decisionBoundary && !e->boundarySeeded) {
                int pending = 0;
                for (int v = 1; v <= e->varCount; v++)
                    if (e->decisionBoundary[v] && e->value[v] < 0) { pending = 1; break; }
                if (!pending) {
                    e->boundarySeeded = 1;
                    int8_t *facts = (int8_t *)malloc((size_t)e->varCount+1);
                    if (facts) { XorUnderAssumptions(f, e->value, e->phase, facts, 100.0); free(facts); }
                }
            }
            int polarity = 1;
            int v = DecideVSIDS(e, &polarity);
            if (v == 0) break;
            curLevel++;
            e->curLevel = curLevel;
            e->levelMark[curLevel] = e->trailTop;
            PushAssign(e, v, polarity, curLevel, -1);
            conflict = Propagate(e, e->trailTop - 1);
        } else {
            if (curLevel == 0) {
                DestroyEngine(e);
                return UNSATISFIED;
            }
            int bjLevel;
            int sz = AnalyzeConflict(e, &bjLevel);
            if (sz < 1) {
                fprintf(stderr, "错误：冲突分析状态不满足断言条件\n");
                DestroyEngine(e);
                return UNKNOWN;
            }
            VarDecay(e);
            AddLearnt(e, learntBuf, sz);
            BacktrackTo(e, bjLevel, &curLevel);

            conflict = Propagate(e, e->trailTop);
            if (!conflict) {
                int lit0 = learntBuf[0];
                int var0 = lit0 > 0 ? lit0 : -lit0;
                if (e->value[var0] == -1) {
                    PushAssign(e, var0, lit0 > 0 ? 1 : 0, curLevel, e->clauseCount - 1);
                    conflict = Propagate(e, e->trailTop - 1);
                } else if (LitVal(e, lit0) != 1) {
                    e->conflictClause = e->clauseCount - 1;
                    e->conflicts++;
                    conflict = 1;
                }
            }
        }
    }

    if (timedOut) {
        DestroyEngine(e);
        return UNKNOWN;
    }

    for (int v = 1; v <= e->varCount; v++)
        assign[v] = e->value[v] == -1 ? 1 : e->value[v];
    DestroyEngine(e);
    return SATISFIED;
}
