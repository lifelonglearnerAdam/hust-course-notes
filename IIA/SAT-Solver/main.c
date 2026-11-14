#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <math.h>
#include "cnfparser.h"
#include "solver.h"
#include "sudoku.h"

/* 主控、整行交互、结果文件与星形数独游戏。 */
static Formula *g_formula = NULL;
static char g_path[512] = "";

/* 功能：从stdin读取整行并消费坏行剩余内容。
 * 输入：line为容量capacity>=1的可写缓冲。
 * 输出：1成功、0为EOF、-1为过长或含NUL；成功时写NUL结尾文本。
 * 条件：缓冲归调用者所有，去掉行尾换行及CR。 */
static int ReadLine(char *line, size_t capacity)
{
    size_t length = 0;
    int ch, invalid = 0;
    while ((ch = getchar()) != EOF && ch != '\n') {
        if (ch == '\0' || length + 1 >= capacity) invalid = 1;
        else line[length++] = (char)ch;
    }
    if (ch == EOF && length == 0 && !invalid) return 0;
    if (length && line[length - 1] == '\r') length--;
    line[length] = '\0';
    if (invalid) printf("输入过长或包含非法字符，请重新输入\n");
    return invalid ? -1 : 1;
}

/* 功能：跳过字符串前导空白。
 * 输入：text为非NULL且以NUL结束的文本。
 * 输出：借用的首个非空白或结束符指针；不修改文本。 */
static const char *SkipSpace(const char *text)
{
    while (isspace((unsigned char)*text)) text++;
    return text;
}

/* 功能：读取一个完整整数token并检查int范围。
 * 输入：text指向有效文本游标，value为可写输出。
 * 输出：成功1并写value、推进游标；失败0且不写输出。
 * 条件：token之后须为空白或字符串结尾。 */
static int ReadInteger(const char **text, int *value)
{
    const char *start = SkipSpace(*text);
    char *end;
    errno = 0;
    long number = strtol(start, &end, 10);
    if (start == end || errno == ERANGE || number < INT_MIN || number > INT_MAX ||
        (*end && !isspace((unsigned char)*end))) return 0;
    *value = (int)number;
    *text = end;
    return 1;
}

/* 功能：检查整行只含一个整数（允许两端空白）。
 * 输入：line为有效文本，value为可写int。
 * 输出：合法1，否则0；失败时value可能已被ReadInteger写入，不可使用。 */
static int ParseSingleInteger(const char *line, int *value)
{
    return ReadInteger(&line, value) && *SkipSpace(line) == '\0';
}

/* 功能：分配并初始化变元赋值数组，全部置为-1。
 * 输入：formula为公式，varCount须非负且数组大小可表示。
 * 输出：varCount+1个int的数组或NULL；调用者free，0号不用。 */
static int *NewAssignment(const Formula *formula)
{
    if (!formula || formula->varCount < 0 ||
        (size_t)formula->varCount > SIZE_MAX / sizeof(int) - 1) return NULL;
    size_t count = (size_t)formula->varCount + 1;
    int *assign = malloc(count * sizeof(*assign));
    if (assign) for (size_t i = 0; i < count; i++) assign[i] = -1;
    return assign;
}

/* 功能：构造同名.res路径，仅替换文件名中的扩展名。
 * 输入：path为非NULL路径，目录中的点不参与扩展名判断。
 * 输出：新分配的路径或NULL；调用者free，不修改path。 */
static char *ResultPath(const char *path)
{
    const char *base = strrchr(path, '/');
    base = base ? base + 1 : path;
    const char *dot = strrchr(base, '.');
    size_t stem = dot && dot != base ? (size_t)(dot - path) : strlen(path);
    if (stem > SIZE_MAX - 5) return NULL;
    char *result = malloc(stem + 5);
    if (result) {
        memcpy(result, path, stem);
        memcpy(result + stem, ".res", 5);
    }
    return result;
}

/* 功能：把求解状态、SAT模型及CPU毫秒写入同名.res文件。
 * 输入：path为输入路径；result为状态；SAT时assign含完整模型。
 * 输出：写入成功1，否则0并报告错误；内部路径和流由本函数释放。
 * 条件：不覆盖与输入同路径的结果文件，时间值是调用者提供的测量。 */
static int WriteResult(const char *path, int result, const int *assign,
                       int var_count, double milliseconds)
{
    char *result_path = ResultPath(path);
    if (!result_path) {
        fprintf(stderr, "错误：无法分配结果文件路径\n");
        return 0;
    }
    /* 批量接口可接收任意扩展名；不得把输入本身当结果覆盖。 */
    if (strcmp(result_path, path) == 0) {
        fprintf(stderr, "错误：结果路径与输入相同，拒绝覆盖输入 %s\n", path);
        free(result_path);
        return 0;
    }
    FILE *file = fopen(result_path, "w");
    if (!file) {
        fprintf(stderr, "错误：无法写入结果文件 %s\n", result_path);
        free(result_path);
        return 0;
    }
    int ok = fprintf(file, "s %d\n", result) >= 0;
    if (result == SATISFIED) {
        if (fprintf(file, "v ") < 0) ok = 0;
        for (int i = 1; i <= var_count; i++)
            if (fprintf(file, "%d ", assign[i] == 0 ? -i : i) < 0) ok = 0;
        if (fprintf(file, "\n") < 0) ok = 0;
    }
    if (fprintf(file, "t %.3f\n", milliseconds) < 0) ok = 0;
    if (fclose(file) != 0) ok = 0;
    if (!ok) fprintf(stderr, "错误：结果文件写入失败 %s\n", result_path);
    free(result_path);
    return ok;
}

/* 功能：从整行路径加载CNF并打印内部子句。
 * 输入：stdin提供路径，可含空格；使用当前公式g_formula。
 * 输出：无返回值；成功替换全局公式并释放旧公式，失败保留旧公式。 */
static void LoadAndShowCnf(void)
{
    char path[sizeof(g_path)];
    printf("请输入 cnf 文件路径: ");
    if (ReadLine(path, sizeof(path)) != 1) return;
    if (!path[0]) { printf("路径不能为空\n"); return; }
    Formula *loaded = ParseCnfFile(path);
    if (!loaded) return;
    DestroyFormula(g_formula);
    g_formula = loaded;
    strcpy(g_path, path);
    printf("解析完成，逐条子句如下（可与原文件对照验证）:\n");
    PrintFormula(g_formula);
}

/* 功能：求解当前公式、显示结果与CPU时间，并保存.res。
 * 输入：已加载的g_formula及g_path；未加载时只提示。
 * 输出：无返回值；不修改当前公式，内部副本与赋值由本函数释放。 */
static void SolveCurrentCnf(void)
{
    if (!g_formula) { printf("请先选择菜单1加载算例\n"); return; }
    Formula *copy = CopyFormula(g_formula);
    int *assign = NewAssignment(copy);
    if (!copy || !assign) {
        printf("错误：无法分配求解内存\n");
        DestroyFormula(copy);
        free(assign);
        return;
    }
    clock_t start = clock();
    int result = Dpll(copy, assign);
    double milliseconds = (double)(clock() - start) * 1000.0 / CLOCKS_PER_SEC;
    if (result == SATISFIED) {
        printf("求解结果：满足（SAT）\n变元赋值：");
        for (int i = 1; i <= copy->varCount; i++)
            printf("%d ", assign[i] == 0 ? -i : i);
        printf("\n");
    } else if (result == UNSATISFIED) printf("求解结果：不满足(UNSAT)\n");
    else printf("求解结果：未定(UNKNOWN)\n");
    printf("求解耗时：%.3f毫秒\n", milliseconds);
    if (WriteResult(g_path, result, assign, copy->varCount, milliseconds))
        printf("结果文件已经保存\n");
    free(assign);
    DestroyFormula(copy);
}

/* 功能：显示棋盘，用方括号标记原提示格。
 * 输入：board为当前棋盘，orig为81格原提示留底。
 * 输出：写stdout，无返回值；不修改输入棋盘或留底。 */
static void DrawBoard(const Sudoku *board, const int orig[81])
{
    for (int r = 0; r < 9; r++) {
        if (r == 3 || r == 6) printf("---------+---------+---------\n");
        for (int c = 0; c < 9; c++) {
            if (c == 3 || c == 6) printf("|");
            int value = board->grid[r * 9 + c];
            if (orig[r * 9 + c]) printf("[%d]", value);
            else if (value) printf(" %d ", value);
            else printf(" . ");
        }
        printf("\n");
    }
}

/* 功能：按九行格式显示完整答案。
 * 输入：solution为已验证的81格完整解。
 * 输出：写stdout，无返回值；不修改solution。 */
static void DrawAnswer(const int solution[81])
{
    printf("完整答案：\n");
    for (int r = 0; r < 9; r++) {
        for (int c = 0; c < 9; c++) {
            if (c == 3 || c == 6) printf("|");
            printf("%d", solution[r * 9 + c]);
        }
        printf("\n");
    }
}

/* 功能：检查指定填数与行、列、宫、星形区已有数字的冲突。
 * 输入：board为只读棋盘；r/c/k取1..9，目标格不参与自比较。
 * 输出：冲突格下标0..80，无冲突-1，参数越界或空棋盘-2。
 * 条件：星形位置与sudoku.c一致，不修改board。 */
static int CheckConflict(const Sudoku *board, int r, int c, int k)
{
    static const int star[9] = {13, 20, 24, 37, 40, 43, 56, 60, 67};
    if (!board || r < 1 || r > 9 || c < 1 || c > 9 || k < 1 || k > 9) return -2;
    int target = (r - 1) * 9 + c - 1;
    for (int i = 0; i < 81; i++) {
        if (i == target || board->grid[i] != k) continue;
        if (i / 9 == r - 1 || i % 9 == c - 1 ||
            (i / 27 == (r - 1) / 3 && (i % 9) / 3 == (c - 1) / 3)) return i;
    }
    int target_is_star = 0;
    for (int i = 0; i < 9; i++) if (star[i] == target) target_is_star = 1;
    if (target_is_star)
        for (int i = 0; i < 9; i++)
            if (star[i] != target && board->grid[star[i]] == k) return star[i];
    return -1;
}

/* 功能：校验范围、原提示与行列宫星形约束，按需要求满盘。
 * 输入：board及orig均含81格，require_full非零表示不能有空格。
 * 输出：合法1，否则0；不修改输入，不与某一缓存解比较。 */
static int BoardIsValid(const Sudoku *board, const int orig[81], int require_full)
{
    for (int i = 0; i < 81; i++) {
        int value = board->grid[i];
        if (value < 0 || value > 9 || (require_full && value == 0) ||
            (orig[i] && value != orig[i])) return 0;
        if (value && CheckConflict(board, i / 9 + 1, i % 9 + 1, value) != -1) return 0;
    }
    return 1;
}

/* 功能：把当前棋盘编码为CNF并求一个一致完整解。
 * 输入：board为只读棋盘；solved为输出；milliseconds可为NULL。
 * 输出：求解状态；SAT时写solved，时间指针非空时写求解CPU毫秒。
 * 条件：不改board；内部公式/赋值释放，转换后的解须通过规则校验。 */
static int SolveBoard(const Sudoku *board, Sudoku *solved, double *milliseconds)
{
    if (milliseconds) *milliseconds = 0.0;
    if (!BoardIsValid(board, board->grid, 0)) return UNSATISFIED;
    Formula *formula = SudokuToCnf(board);
    int *assign = NewAssignment(formula);
    if (!formula || !assign) {
        printf("错误：无法分配数独求解内存\n");
        DestroyFormula(formula);
        free(assign);
        return UNKNOWN;
    }
    clock_t start = clock();
    int result = Dpll(formula, assign);
    if (milliseconds)
        *milliseconds = (double)(clock() - start) * 1000.0 / CLOCKS_PER_SEC;
    if (result == SATISFIED) {
        *solved = *board;
        if (FillSudokuFromAssign(solved, assign, formula->varCount) != 0 ||
            !BoardIsValid(solved, board->grid, 1)) {
            printf("错误：求解赋值无法转换为合法完整棋盘\n");
            result = UNKNOWN;
        }
    }
    free(assign);
    DestroyFormula(formula);
    return result;
}

/* 功能：严格解析f三参数、h两参数或s无参数的游戏命令。
 * 输入：line为整行文本，command及values为可写输出。
 * 输出：合法1，否则0；失败时部分输出可能已写，不得使用。
 * 条件：拒绝多余token；坐标和数字范围由游戏循环检查。 */
static int ParseGameCommand(const char *line, char *command, int values[3])
{
    line = SkipSpace(line);
    if (!*line) return 0;
    *command = *line++;
    if (*line && !isspace((unsigned char)*line)) return 0;
    int count = *command == 'f' ? 3 : *command == 'h' ? 2 : *command == 's' ? 0 : -1;
    if (count < 0) return 0;
    for (int i = 0; i < count; i++) if (!ReadInteger(&line, &values[i])) return 0;
    return *SkipSpace(line) == '\0';
}

/* 功能：处理填数、提示、认输，满盘符合实际约束时通关。
 * 输入：board保留初始提示；solution为供认输显示的完整缓存解。
 * 输出：无返回值；原位更新玩家棋盘，原提示始终固定。
 * 条件：h按当前盘求一致提示；s、通关或EOF退出，不接管board。 */
static void PlayGameLoop(Sudoku *board, const int solution[81])
{
    int orig[81];
    memcpy(orig, board->grid, sizeof(orig));
    for (;;) {
        DrawBoard(board, orig);
        if (BoardIsValid(board, orig, 1)) { printf("恭喜，通关成功！\n"); return; }
        printf("指令: f 行 列 数(填字)|h 行 列(提示)|s(认输看答案): ");
        char line[512], command;
        int values[3], status = ReadLine(line, sizeof(line));
        if (status == 0) return;
        if (status < 0) continue;
        if (!ParseGameCommand(line, &command, values)) { printf("无效指令\n"); continue; }
        if (command == 's') {
            Sudoku answer = *board;
            memcpy(answer.grid, solution, sizeof(answer.grid));
            if (BoardIsValid(&answer, orig, 1)) DrawAnswer(solution);
            else printf("错误：缓存答案不合法\n");
            return;
        }
        int r = values[0], c = values[1];
        if (r < 1 || r > 9 || c < 1 || c > 9 ||
            (command == 'f' && (values[2] < 1 || values[2] > 9))) {
            printf(command == 'f' ? "行、列、数字必须在1..9\n" : "行、列必须在1..9\n");
            continue;
        }
        int idx = (r - 1) * 9 + c - 1;
        if (orig[idx]) { printf("这是提示数格，不能填\n"); continue; }
        if (board->grid[idx]) { printf("该格已有数字\n"); continue; }
        if (command == 'f') {
            int conflict = CheckConflict(board, r, c, values[2]);
            if (conflict != -1) {
                printf("与%d行%d列冲突\n", conflict / 9 + 1, conflict % 9 + 1);
                continue;
            }
            board->grid[idx] = values[2];
            printf("已填入\n");
        } else {
            Sudoku consistent;
            int result = SolveBoard(board, &consistent, NULL);
            if (result == SATISFIED) {
                board->grid[idx] = consistent.grid[idx];
                printf("提示：%d行%d列填%d\n", r, c, board->grid[idx]);
            } else if (result == UNSATISFIED) printf("当前填写无解，无法提供提示\n");
            else printf("无法完成求解，未改动棋盘\n");
        }
    }
}

/* 功能：读取格局路径和正局号，求解后进入星形数独游戏。
 * 输入：stdin提供路径及局号，实际可用局数由LoadSudoku检查。
 * 输出：无返回值；显示状态和CPU时间，棋盘由本函数释放。 */
static void PlaySudoku(void)
{
    char path[512], line[512];
    int puzzle_no;
    printf("请输入数独格局文件路径：");
    if (ReadLine(path, sizeof(path)) != 1) return;
    if (!path[0]) { printf("路径不能为空\n"); return; }
    printf("请输入局号(正整数):");
    if (ReadLine(line, sizeof(line)) != 1) return;
    if (!ParseSingleInteger(line, &puzzle_no) || puzzle_no < 1) {
        printf("局号必须是正整数\n");
        return;
    }
    Sudoku *board = LoadSudoku(path, puzzle_no);
    if (!board) return;
    printf("读入第%d局：提示数%d个\n初始格局：\n", puzzle_no, board->clues);
    DrawBoard(board, board->grid);
    Sudoku solved;
    double milliseconds;
    int result = SolveBoard(board, &solved, &milliseconds);
    printf("Dpll求解耗时：%.3f毫秒\n", milliseconds);
    if (result == SATISFIED) {
        printf("该局有解，开始游戏\n");
        PlayGameLoop(board, solved.grid);
    } else if (result == UNSATISFIED) printf("该局无解(格局矛盾)\n");
    else printf("无法完成数独求解\n");
    free(board);
}

/* 功能：批量解析、限时求解并写s/v/t结果文件。
 * 输入：path为CNF路径；limit_ms为非负CPU毫秒上限，0不限时。
 * 输出：正常0、UNKNOWN为3、解析/分配/写出失败为1。
 * 条件：求解CPU时间不含解析与结果IO，内部公式/赋值由本函数释放。 */
static int RunBatch(const char *path, double limit_ms)
{
    Formula *formula = ParseCnfFile(path);
    if (!formula) return 1;
    int *assign = NewAssignment(formula);
    if (!assign) {
        fprintf(stderr, "错误：无法分配求解内存\n");
        DestroyFormula(formula);
        return 1;
    }
    clock_t start = clock();
    int result = DpllLimit(formula, assign, limit_ms);
    double milliseconds = (double)(clock() - start) * 1000.0 / CLOCKS_PER_SEC;
    int written = WriteResult(path, result, assign, formula->varCount, milliseconds);
    printf("s %d\nt %.3f\n", result, milliseconds);
    free(assign);
    DestroyFormula(formula);
    return !written ? 1 : result == UNKNOWN ? 3 : 0;
}

/* 功能：根据参数进入批量模式，否则运行交互菜单。
 * 输入：argv为sat <cnf> [非负CPU限时ms]，无参数时从stdin读取。
 * 输出：批量模式转发RunBatch状态；参数错误1，菜单结束0。
 * 条件：退出菜单时释放全局公式，批量模式不加载全局状态。 */
int main(int argc, char **argv)
{
    if (argc >= 2) {
        double limit = 0.0;
        if (argc > 3) { fprintf(stderr, "用法：sat <cnf> [CPU时间上限ms]\n"); return 1; }
        if (argc == 3) {
            char *end;
            errno = 0;
            limit = strtod(argv[2], &end);
            if (end == argv[2] || *end || errno == ERANGE || !isfinite(limit) || limit < 0) {
                fprintf(stderr, "错误：时间上限必须为有限非负数\n");
                return 1;
            }
        }
        return RunBatch(argv[1], limit);
    }
    for (;;) {
        printf("\n===== SAT 求解器（基于 DPLL）=====\n");
        printf("1. 读取并解析 CNF 文件（显示子句验证解析）\n");
        printf("2. DPLL 求解当前算例\n3. 星形数独游戏\n0. 退出\n请选择: ");
        char line[512];
        int choice, status = ReadLine(line, sizeof(line));
        if (status == 0) break;
        if (status < 0) continue;
        if (!ParseSingleInteger(line, &choice)) { printf("无效选择\n"); continue; }
        if (choice == 0) break;
        switch (choice) {
        case 1: LoadAndShowCnf(); break;
        case 2: SolveCurrentCnf(); break;
        case 3: PlaySudoku(); break;
        default: printf("无效选择\n");
        }
    }
    DestroyFormula(g_formula);
    return 0;
}
