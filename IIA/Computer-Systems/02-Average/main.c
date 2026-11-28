#include "grades.h"
#include <assert.h>
#include <limits.h>


#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef void (*average_function)(exp2_student *, size_t);
typedef int (*sort_function)(exp2_student *, size_t);

static void initialize(exp2_student *students, size_t count)
{
    uint32_t state = 20261102u;
    memset(students, 0, count * sizeof(*students));
    for (size_t i = 0; i < count; ++i) {
        unsigned int number = (unsigned int)i % 1000000u;
        snprintf(students[i].name, sizeof(students[i].name), "S%06u", number);
        snprintf(students[i].sid, sizeof(students[i].sid), "U%09u", number);
        for (size_t course = 0; course < 8; ++course) {
            state = state * 1664525u + 1013904223u;
            students[i].scores[course] = (short)(state % 101u);
        }
    }
    if (count != 0) {
        strcpy(students[0].name, "Zimo");
        strcpy(students[0].sid, "U000000004"); /* public demonstration ID */
        for (int course = 0; course < 8; ++course)
            students[0].scores[course] = (short)(80 + course);
    }
}

static void display(const exp2_student *students, size_t count)
{
    puts("name    sid        scores(8 courses)                 average");
    for (size_t i = 0; i < count; ++i) {
        printf("%-7s %-10s", students[i].name, students[i].sid);
        for (size_t course = 0; course < 8; ++course)
            printf(" %3d", students[i].scores[course]);
        printf(" %7d\n", students[i].average);
    }
}

static int equal_records(const exp2_student *a, const exp2_student *b, size_t n)
{
    /* 逐字段比较，不比较结构体的填充字节。 */
    for (size_t i = 0; i < n; ++i)
        if (strcmp(a[i].name, b[i].name) != 0 ||
            strcmp(a[i].sid, b[i].sid) != 0 ||
            memcmp(a[i].scores, b[i].scores, sizeof(a[i].scores)) != 0 ||
            a[i].average != b[i].average)
            return 0;
    return 1;
}

static int elapsed(clock_t begin, clock_t end, double *milliseconds)
{
    if (begin == (clock_t)-1 || end == (clock_t)-1 || end < begin)
        return 1;
    *milliseconds = (double)(end - begin) * 1000.0 / CLOCKS_PER_SEC;
    return 0;
}

int exp2_grades_demo(void)
{
    enum { N = 8 };
    exp2_student input[N], expected[N], work[N];
    average_function functions[] = {
        exp2_average_c, exp2_average_asm, exp2_average_unrolled
    };
    const char *names[] = {"C", "ASM-loop", "ASM-unrolled"};
    initialize(input, N);
    memcpy(expected, input, sizeof(input));
    exp2_average_c(expected, N);
    exp2_sort_bubble(expected, N);
    printf("sizeof(student)=%zu; name=0 sid=%zu scores=%zu average=%zu\n",
           sizeof(exp2_student), offsetof(exp2_student, sid),
           offsetof(exp2_student, scores), offsetof(exp2_student, average));
    /* 任务2/3只替换平均分函数，其余数据、排序和显示步骤相同。 */
    for (size_t which = 0; which < 3; ++which) {
        memcpy(work, input, sizeof(input));
        clock_t begin = clock();
        functions[which](work, N);
        clock_t end = clock();
        double average_ms, sort_ms;
        if (elapsed(begin, end, &average_ms)) return 1;
        printf("\n%s: before sorting (averages computed)\n", names[which]);
        display(work, N);
        begin = clock();
        exp2_sort_bubble(work, N);
        end = clock();
        if (elapsed(begin, end, &sort_ms)) return 1;
        puts("After sorting (descending):");
        display(work, N);
        printf("average %.3f ms; bubble sort %.3f ms\n", average_ms, sort_ms);
        if (!equal_records(work, expected, N)) return 1;
    }
    memcpy(work, input, sizeof(input));
    exp2_average_c(work, N);
    if (exp2_sort_merge(work, N) || !equal_records(work, expected, N)) return 1;
    puts("Three average implementations and two sorts: PASS");
    puts("8-student times demonstrate separate timing only; use --benchmark for comparison.");
    return 0;
}

enum { AVG_N = 4096, AVG_REPEATS = 256, SORT_N = 1024, SORT_REPEATS = 8, ROUNDS = 5 };

static double median(double *values)
{
    for (int i = 1; i < ROUNDS; ++i) {
        double value = values[i];
        int j = i;
        while (j > 0 && values[j - 1] > value) {
            values[j] = values[j - 1];
            --j;
        }
        values[j] = value;
    }
    return values[ROUNDS / 2];
}

int exp2_grades_benchmark(void)
{
    exp2_student *input = malloc(AVG_N * sizeof(*input));
    exp2_student *expected = malloc(AVG_N * sizeof(*expected));
    exp2_student *work = malloc(AVG_N * sizeof(*work));
    if (!input || !expected || !work) {
        free(input); free(expected); free(work);
        return 1;
    }
    int result = 1;
    initialize(input, AVG_N);
    memcpy(expected, input, AVG_N * sizeof(*input));
    exp2_average_c(expected, AVG_N);
    average_function averages[] = {
        exp2_average_c, exp2_average_asm, exp2_average_unrolled
    };
    const char *average_names[] = {"C", "ASM-loop", "ASM-unrolled"};
    double average_times[3][ROUNDS];
    double sort_times[2][ROUNDS];
    sort_function sorts[] = {exp2_sort_bubble, exp2_sort_merge};
    const char *sort_names[] = {"bubble", "merge"};
    printf("Experiment 2 timing: GCC %s; process CPU time; seed=20261102; rounds=%d\n",
           __VERSION__, ROUNDS);
    printf("average: N=%d repeats=%d; sort: N=%d repeats=%d\n",
           AVG_N, AVG_REPEATS, SORT_N, SORT_REPEATS);
    puts("Average timing includes indirect calls; sorting excludes input reset/checks but includes merge allocation.");
    for (size_t which = 0; which < 3; ++which) {
        memcpy(work, input, AVG_N * sizeof(*input));
        averages[which](work, AVG_N);
        if (!equal_records(work, expected, AVG_N)) goto cleanup;
    }
    for (int round = 0; round < ROUNDS; ++round) {
        /* 轮换先测的版本，避免固定顺序；相同输入、相同调用次数。 */
        for (int pass = 0; pass < 3; ++pass) {
            int which = (round + pass) % 3;
            memcpy(work, input, AVG_N * sizeof(*input));
            average_function volatile function = averages[which];
            clock_t begin = clock();
            for (int repeat = 0; repeat < AVG_REPEATS; ++repeat)
                function(work, AVG_N);
            clock_t end = clock();
            if (elapsed(begin, end, &average_times[which][round]) ||
                !equal_records(work, expected, AVG_N)) goto cleanup;
        }
        printf("average round %d: C=%.3f ASM-loop=%.3f ASM-unrolled=%.3f ms PASS\n",
               round + 1, average_times[0][round], average_times[1][round],
               average_times[2][round]);
    }
    /* 排序使用同一份尚未排序的数据；每次计时前重新复制，避免测成已排序。 */
    memcpy(input, expected, AVG_N * sizeof(*input));
    exp2_sort_bubble(expected, SORT_N);
    for (int which = 0; which < 2; ++which) {
        memcpy(work, input, SORT_N * sizeof(*input));
        if (sorts[which](work, SORT_N) || !equal_records(work, expected, SORT_N))
            goto cleanup;
    }
    for (int round = 0; round < ROUNDS; ++round) {
        for (int pass = 0; pass < 2; ++pass) {
            int which = (round + pass) % 2;
            sort_times[which][round] = 0;
            sort_function volatile function = sorts[which];
            for (int repeat = 0; repeat < SORT_REPEATS; ++repeat) {
                memcpy(work, input, SORT_N * sizeof(*input));
                clock_t begin = clock();
                int status = function(work, SORT_N);
                clock_t end = clock();
                double ms;
                if (status || elapsed(begin, end, &ms) ||
                    !equal_records(work, expected, SORT_N)) goto cleanup;
                sort_times[which][round] += ms;
            }
        }
        printf("sort round %d: bubble=%.3f merge=%.3f ms PASS\n", round + 1,
               sort_times[0][round], sort_times[1][round]);
    }
    for (int which = 0; which < 3; ++which) {
        double ms = median(average_times[which]);
        printf("median average %-12s %.3f ms; range %.3f..%.3f ms\n",
               average_names[which], ms, average_times[which][0], average_times[which][ROUNDS-1]);
    }
    for (int which = 0; which < 2; ++which) {
        double ms = median(sort_times[which]);
        printf("median sort    %-12s %.3f ms; range %.3f..%.3f ms\n",
               sort_names[which], ms, sort_times[which][0], sort_times[which][ROUNDS-1]);
    }
    puts("Experiment 2 correctness/timing: PASS");
    result = 0;
cleanup:
    if (result) fputs("Experiment 2 verification/allocation/clock failure\n", stderr);
    free(input); free(expected); free(work);
    return result;
}

/* 普通C自检，迁移原C++测试的边界和记录不变检查。 */
static int check_grades(void)
{
    enum { COUNT = 129 };
    exp2_student input[COUNT], expected[COUNT], work[COUNT];
    initialize(input, COUNT);
    uint32_t random = 20261102u;
    for (size_t i = 0; i < COUNT; ++i) {
        for (size_t k = 0; k < 8; ++k) {
            random = random * 1664525u + 1013904223u;
            input[i].scores[k] = (short)((int)(random & 65535u) - 32768);
        }
    }
    for (size_t k = 0; k < 8; ++k) {
        input[0].scores[k] = 0; input[1].scores[k] = 100;
        input[2].scores[k] = SHRT_MIN; input[3].scores[k] = SHRT_MAX;
        input[4].scores[k] = 0;
    }
    input[4].scores[0] = -7;
    memcpy(expected, input, sizeof(input));
    for (size_t i = 0; i < COUNT; ++i) {
        int sum = 0;
        for (size_t k = 0; k < 8; ++k) sum += input[i].scores[k];
        expected[i].average = (short)(sum / 8);
    }
    average_function functions[] = {exp2_average_c, exp2_average_asm, exp2_average_unrolled};
    for (int f = 0; f < 3; ++f) {
        memcpy(work, input, sizeof(input));
        functions[f](work, COUNT);
        assert(equal_records(work, expected, COUNT));
        functions[f](NULL, 0);
    }
    sort_function sorts[] = {exp2_sort_bubble, exp2_sort_merge, exp2_sort_binary_insertion, exp2_sort_counting};
    for (int shape = 0; shape < 4; ++shape) {
        for (size_t i = 0; i < COUNT; ++i) {
            input[i].average = shape == 0 ? (short)((i * 17) % 11) :
                shape == 1 ? (short)i : shape == 2 ? (short)(COUNT-i) : 50;
        }
        memcpy(expected, input, sizeof(input));
        /* 独立的稳定插入排序作为参考，不复用被测冒泡或归并。 */
        for (size_t i = 1; i < COUNT; ++i) {
            exp2_student value = expected[i];
            size_t j = i;
            while (j > 0 && expected[j-1].average < value.average) {
                expected[j] = expected[j-1]; --j;
            }
            expected[j] = value;
        }
        for (size_t f = 0; f < sizeof(sorts) / sizeof(sorts[0]); ++f) {
            memcpy(work, input, sizeof(input));
            assert(sorts[f](work, COUNT) == 0);
            assert(equal_records(work, expected, COUNT));
            assert(sorts[f](NULL, 0) == 0);
            assert(sorts[f](work, 1) == 0);
        }
    }
    puts("Average boundaries and unchanged fields; stable descending sorts: PASS");
    return 0;
}

int main(int argc, char **argv)
{
    if (argc == 1) return exp2_grades_demo();
    if (argc == 2 && strcmp(argv[1], "--check") == 0) return check_grades();
    if (argc == 2 && strcmp(argv[1], "--benchmark") == 0) return exp2_grades_benchmark();
    fprintf(stderr, "Usage: %s [--check|--benchmark]\n", argv[0]);
    return 2;
}
