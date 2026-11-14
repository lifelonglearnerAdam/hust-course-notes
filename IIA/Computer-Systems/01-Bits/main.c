#include "lab.h"

/* main.c包含演示、普通判断函数和计时；算法在storage.c、bitops.c。 */

#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define N 5
#define N1 2
#define N2 3

static int same_student(const student *a, const student *b)
{
    return strcmp(a->name, b->name) == 0
        && a->age == b->age
        && memcmp(&a->score, &b->score, sizeof(a->score)) == 0
        && strcmp(a->remark, b->remark) == 0;
}

static void print_students(const char *title, const student *s, int count)
{
    puts(title);
    for (int i = 0; i < count; ++i)
        printf("[%d] name=%s age=%hd score=%.2f remark=%s\n",
               i, s[i].name, s[i].age, s[i].score, s[i].remark);
}

static void print_hex(const char *buf, size_t len)
{
    for (size_t i = 0; i < len; ++i) {
        if (i % 16 == 0)
            printf("%04zx: ", i);
        printf("%02X ", (unsigned int)(unsigned char)buf[i]);
        if (i % 16 == 15 || i + 1 == len)
            putchar('\n');
    }
}

static void print_bits(uint32_t value, int high, int low)
{
    for (int bit = high; bit >= low; --bit)
        putchar(((value >> bit) & 1u) ? '1' : '0');
}

static void show_score(const float *score)
{
    uint32_t bits;
    memcpy(&bits, score, sizeof(bits));
    printf("score = %.2f, raw bits = 0x%08X\n", *score, (unsigned int)bits);
    printf("sign | exponent | fraction = ");
    print_bits(bits, 31, 31);
    printf(" | ");
    print_bits(bits, 30, 23);
    printf(" | ");
    print_bits(bits, 22, 0);
    putchar('\n');
    printf("score bytes in increasing address order:\n");
    print_hex((const char *)score, sizeof(*score));
}

int exp1_storage_demo(void)
{
    /* Record 0 uses the permitted name Zimo and student-ID suffix 14. */
    student beforecompress[N] = {
        {"Zimo", 20, 14.0f, "self"},
        {"Alice", 19, 90.5f, "ok"},
        {"Bob", 21, 76.0f, "lab"},
        {"Chen", 20, 88.0f, "C"},
        {"Eve", 18, 95.0f, "WSL"}
    };
    student decompress[N] = {0};
    char message[sizeof(beforecompress)] = {0};

    printf("sizeof(student)=%zu, original bytes=%zu\n",
           sizeof(student), sizeof(beforecompress));
    printf("offsets: name=%zu age=%zu score=%zu remark=%zu\n",
           offsetof(student, name), offsetof(student, age),
           offsetof(student, score), offsetof(student, remark));
    for (int i = 0; i < N; ++i) {
        const student *p = &beforecompress[i];
        printf("record[%d]: base=%p name=%p age=%p score=%p remark=%p\n",
               i, (const void *)p, (const void *)p->name,
               (const void *)&p->age, (const void *)&p->score,
               (const void *)p->remark);
    }
    print_students("Before compression:", beforecompress, N);

    int len1 = pack_student_bytebybyte(beforecompress, N1, message);
    int len2 = pack_student_whole(beforecompress + N1, N2, message + len1);
    int total = len1 + len2;
    int restored = restore_student(message, total, decompress);
    /* GDB_CHECKPOINT: both packed and restored data are now available. */
    printf("len1=%d len2=%d total=%d restored=%d\n", len1, len2, total, restored);
    assert(restored == N);

    size_t expected = 0;
    for (int i = 0; i < N; ++i) {
        expected += strlen(beforecompress[i].name) + 1
                  + sizeof(beforecompress[i].age) + sizeof(beforecompress[i].score)
                  + strlen(beforecompress[i].remark) + 1;
        assert(same_student(&beforecompress[i], &decompress[i]));
    }
    assert((size_t)total == expected);
    assert((size_t)total <= sizeof(message));
    print_students("After restoration:", decompress, restored);
    printf("Used/original = %.2f%%; saved = %.2f%%\n",
           100.0 * total / sizeof(beforecompress),
           100.0 * (1.0 - (double)total / sizeof(beforecompress)));
    puts("First 40 bytes of message (zero-initialized tail if used bytes < 40):");
    print_hex(message, 40);
    show_score(&beforecompress[0].score);
    puts("round-trip and length checks: PASS");
    return 0;
}


#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>
/* Reference implementations and test harness are not operator-restricted. */
static int absVal_standard(int x) { return x < 0 ? -x : x; }
static int negate_standard(int x) { return -x; }
static int bitAnd_standard(int x, int y) { return x & y; }
static int bitOr_standard(int x, int y) { return x | y; }
static int bitXor_standard(int x, int y) { return x ^ y; }
static int isTmax_standard(int x) { return x == INT_MAX; }

static int bitCount_standard(int x)
{
    unsigned int u = (unsigned int)x;
    int count = 0;
    for (int bit = 0; bit < 32; ++bit) {
        count += (int)(u & 1u);
        u >>= 1;
    }
    return count;
}

static int bitMask_standard(int highbit, int lowbit)
{
    unsigned int result = 0;
    for (int bit = lowbit; bit <= highbit; ++bit)
        result |= 1u << bit;
    return (int)result;
}

static int addOK_standard(int x, int y)
{
    int64_t sum = (int64_t)x + y;
    return sum < INT_MIN || sum > INT_MAX;
}

static int byteSwap_standard(int x, int n, int m)
{
    unsigned int u = (unsigned int)x;
    unsigned int bytes[4];
    for (int i = 0; i < 4; ++i)
        bytes[i] = (u >> (8 * i)) & 0xFFu;
    unsigned int temp = bytes[n];
    bytes[n] = bytes[m];
    bytes[m] = temp;
    unsigned int result = 0;
    for (int i = 0; i < 4; ++i)
        result |= bytes[i] << (8 * i);
    return (int)result;
}

static int bang_standard(int x) { return !x; }

static int bitParity_standard(int x)
{
    unsigned int u = (unsigned int)x;
    int zero_count = 0;
    for (int bit = 0; bit < 32; ++bit)
        if (((u >> bit) & 1u) == 0)
            ++zero_count;
    return zero_count % 2;
}

enum {
    ABS, NEGATE, AND, OR, XOR, TMAX, COUNT, MASK, ADD, SWAP, BANG, PARITY,
    FUNCTION_COUNT
};

typedef struct {
    const char *name;
    unsigned long checks;
    unsigned long failures;
} test_result;

static void check(test_result *result, int x, int y, int got, int expected)
{
    ++result->checks;
    if (got != expected) {
        ++result->failures;
        if (result->failures <= 3)
            printf("FAIL %-10s x=0x%08X y=0x%08X got=0x%08X expected=0x%08X\n",
                   result->name, (unsigned int)x, (unsigned int)y,
                   (unsigned int)got, (unsigned int)expected);
    }
}

static void check_unary(test_result *results, int x)
{
    if (x != INT_MIN) {
        check(&results[ABS], x, 0, absVal(x), absVal_standard(x));
        check(&results[NEGATE], x, 0, negate(x), negate_standard(x));
    }
    check(&results[TMAX], x, 0, isTmax(x), isTmax_standard(x));
    check(&results[COUNT], x, 0, bitCount(x), bitCount_standard(x));
    check(&results[BANG], x, 0, bang(x), bang_standard(x));
    check(&results[PARITY], x, 0, bitParity(x), bitParity_standard(x));
}

static void check_binary(test_result *results, int x, int y)
{
    check(&results[AND], x, y, bitAnd(x, y), bitAnd_standard(x, y));
    check(&results[OR], x, y, bitOr(x, y), bitOr_standard(x, y));
    check(&results[XOR], x, y, bitXor(x, y), bitXor_standard(x, y));
    check(&results[ADD], x, y, addOK(x, y), addOK_standard(x, y));
}

static uint32_t next_random(uint32_t *state)
{
    uint32_t x = *state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *state = x;
    return x;
}

int exp1_bitops_demo(void)
{
    test_result results[FUNCTION_COUNT] = {
        {"absVal", 0, 0}, {"negate", 0, 0}, {"bitAnd", 0, 0},
        {"bitOr", 0, 0}, {"bitXor", 0, 0}, {"isTmax", 0, 0},
        {"bitCount", 0, 0}, {"bitMask", 0, 0}, {"addOK", 0, 0},
        {"byteSwap", 0, 0}, {"bang", 0, 0}, {"bitParity", 0, 0}
    };
    const unsigned int patterns[] = {
        0u, 1u, 2u, 3u, 5u, 7u, 0xFFFFFFFFu, 0xFFFFFFFEu,
        0x80000000u, 0x80000001u, 0x7FFFFFFFu, 0x7FFFFFFEu,
        0xAAAAAAAAu, 0x55555555u, 0x01010101u, 0x80808080u,
        0x12345678u, 0xDEADBEEFu, 0x000000FFu, 0xFF000000u
    };
    const size_t pattern_count = sizeof(patterns) / sizeof(patterns[0]);
    unsigned long excluded_min_inputs = 0;
    for (size_t i = 0; i < pattern_count; ++i) {
        int x = (int)patterns[i];
        if (x == INT_MIN)
            ++excluded_min_inputs;
        check_unary(results, x);
        for (size_t j = 0; j < pattern_count; ++j)
            check_binary(results, x, (int)patterns[j]);
        for (int n = 0; n < 4; ++n)
            for (int m = 0; m < 4; ++m)
                check(&results[SWAP], x, n * 4 + m,
                      byteSwap(x, n, m), byteSwap_standard(x, n, m));
    }
    for (int high = 0; high < 32; ++high)
        for (int low = 0; low < 32; ++low)
            check(&results[MASK], high, low,
                  bitMask(high, low), bitMask_standard(high, low));

    uint32_t state = 0xC0FFEE01u;
    const unsigned int rounds = 100000;
    for (unsigned int i = 0; i < rounds; ++i) {
        int x = (int)next_random(&state);
        int y = (int)next_random(&state);
        int n = (int)(next_random(&state) & 3u);
        int m = (int)(next_random(&state) & 3u);
        if (x == INT_MIN)
            ++excluded_min_inputs;
        check_unary(results, x);
        check_binary(results, x, y);
        check(&results[SWAP], x, n * 4 + m,
              byteSwap(x, n, m), byteSwap_standard(x, n, m));
    }

    check(&results[MASK], 5, 3, bitMask(5, 3), 0x38);
    check(&results[SWAP], (int)0x12345678u, 7,
          byteSwap((int)0x12345678u, 1, 3), (int)0x56341278u);
    check(&results[SWAP], (int)0xDEADBEEFu, 2,
          byteSwap((int)0xDEADBEEFu, 0, 2), (int)0xDEEFBEADu);
    check(&results[BANG], 3, 0, bang(3), 0);
    check(&results[BANG], 0, 0, bang(0), 1);
    check(&results[PARITY], 5, 0, bitParity(5), 0);
    check(&results[PARITY], 7, 0, bitParity(7), 1);

    puts("Examples:");
    printf("bitMask(5,3) = 0x%08X\n", (unsigned int)bitMask(5, 3));
    printf("byteSwap(0x12345678,1,3) = 0x%08X\n",
           (unsigned int)byteSwap((int)0x12345678u, 1, 3));
    printf("byteSwap(0xDEADBEEF,0,2) = 0x%08X\n",
           (unsigned int)byteSwap((int)0xDEADBEEFu, 0, 2));
    printf("addOK(INT_MAX,1)=%d addOK(INT_MIN,-1)=%d addOK(1,-1)=%d\n",
           addOK(INT_MAX, 1), addOK(INT_MIN, -1), addOK(1, -1));
    printf("Seed=0xC0FFEE01, random rounds=%u, edge patterns=%zu\n",
           rounds, pattern_count);
    printf("INT_MIN excluded from absVal/negate math comparisons: %lu input(s)\n",
           excluded_min_inputs);
    unsigned long checks = 0;
    unsigned long failures = 0;
    for (int i = 0; i < FUNCTION_COUNT; ++i) {
        printf("%-10s checks=%lu failures=%lu\n", results[i].name,
               results[i].checks, results[i].failures);
        checks += results[i].checks;
        failures += results[i].failures;
    }
    printf("TOTAL checks=%lu failures=%lu: %s\n", checks, failures,
           failures == 0 ? "PASS" : "FAIL");
    return failures == 0 ? 0 : 1;
}

enum {
    BENCHMARK_SAMPLES = 4096,
    BENCHMARK_REPEATS = 1024,
    BENCHMARK_TRIALS = 7
};

static int time_unary(int (*volatile function)(int), const int *samples,
                      int repeats, double *seconds,
                      unsigned long long *checksum)
{
    clock_t begin = clock();
    if (begin == (clock_t)-1)
        return 1;
    unsigned long long sum = 0;
    /* 两版都经由volatile函数指针调用，避免内联或将重复调用移出循环。
       累加结果留到计时结束后校验，使计算结果实际参与程序输出。 */
    for (int repeat = 0; repeat < repeats; ++repeat)
        for (int i = 0; i < BENCHMARK_SAMPLES; ++i)
            sum += (unsigned int)function(samples[i]);
    clock_t end = clock();
    if (end == (clock_t)-1 || end <= begin)
        return 1;
    *seconds = (double)(end - begin) / (double)CLOCKS_PER_SEC;
    *checksum = sum;
    return 0;
}

static double benchmark_median(double samples[BENCHMARK_TRIALS])
{
    for (int i = 1; i < BENCHMARK_TRIALS; ++i) {
        double value = samples[i];
        int j = i;
        while (j > 0 && samples[j - 1] > value) {
            samples[j] = samples[j - 1];
            --j;
        }
        samples[j] = value;
    }
    return samples[BENCHMARK_TRIALS / 2];
}

static int benchmark_unary(const char *name, const char *first_name,
                           const char *standard_name,
                           int (*restricted_function)(int),
                           int (*standard_function)(int), const int *samples)
{
    /* 数据生成和正确性检查均在计时区间之外。 */
    unsigned long long sum_per_pass = 0;
    for (int i = 0; i < BENCHMARK_SAMPLES; ++i) {
        int expected = standard_function(samples[i]);
        int got = restricted_function(samples[i]);
        if (got != expected) {
            fprintf(stderr, "%s mismatch at input %d: got=%d expected=%d\n",
                    name, i, got, expected);
            return 1;
        }
        sum_per_pass += (unsigned int)expected;
    }

    int (*functions[2])(int) = {restricted_function, standard_function};
    const char *names[2] = {first_name, standard_name};
    const unsigned long long calls =
        (unsigned long long)BENCHMARK_SAMPLES * BENCHMARK_REPEATS;
    const unsigned long long expected_sum = sum_per_pass * BENCHMARK_REPEATS;
    printf("%s timing: compiler=%s, clock=process CPU time\n", name, __VERSION__);
    printf("CLOCKS_PER_SEC=%ld seed=0xC0FFEE01 inputs=%d repeats=%d\n",
           (long)CLOCKS_PER_SEC, BENCHMARK_SAMPLES, BENCHMARK_REPEATS);
    printf("calls/round=%llu rounds=%d; indirect call and loop overhead included\n",
           calls, BENCHMARK_TRIALS);
    printf("correctness: %d/%d inputs PASS\n", BENCHMARK_SAMPLES, BENCHMARK_SAMPLES);

    for (int which = 0; which < 2; ++which) {
        double unused_seconds;
        unsigned long long warmup_sum;
        if (time_unary(functions[which], samples, 16,
                       &unused_seconds, &warmup_sum) != 0 ||
            warmup_sum != sum_per_pass * 16) {
            fprintf(stderr, "%s timing: %s warmup failed\n", name, names[which]);
            return 1;
        }
    }

    double timings[2][BENCHMARK_TRIALS];
    for (int trial = 0; trial < BENCHMARK_TRIALS; ++trial) {
        unsigned long long checksums[2];
        /* 奇偶轮交替先测哪一版，减少固定测量顺序造成的偏差。 */
        for (int pass = 0; pass < 2; ++pass) {
            int which = (trial + pass) % 2;
            if (time_unary(functions[which], samples, BENCHMARK_REPEATS,
                           &timings[which][trial], &checksums[which]) != 0) {
                fprintf(stderr, "%s timing: clock() failed or interval too short\n", name);
                return 1;
            }
            if (checksums[which] != expected_sum) {
                fprintf(stderr, "%s timing: %s checksum mismatch\n", name, names[which]);
                return 1;
            }
        }
        printf("round %d: %s=%.3f ms %s=%.3f ms checksums=%llu/%llu PASS\n",
               trial + 1, names[0], timings[0][trial] * 1000.0,
               names[1], timings[1][trial] * 1000.0, checksums[0], checksums[1]);
    }

    double medians[2];
    for (int which = 0; which < 2; ++which) {
        medians[which] = benchmark_median(timings[which]);
        printf("median %-7s %.3f ms, %.3f ns/call; range %.3f..%.3f ms\n",
               names[which], medians[which] * 1000.0,
               medians[which] * 1e9 / (double)calls,
               timings[which][0] * 1000.0,
               timings[which][BENCHMARK_TRIALS - 1] * 1000.0);
    }
    printf("%s/%s median ratio=%.3f; checksum=%llu PASS\n",
           names[1], names[0], medians[1] / medians[0], expected_sum);
    return 0;
}

int exp1_bitcount_benchmark(void)
{
    int samples[BENCHMARK_SAMPLES];
    uint32_t state = 0xC0FFEE01u;
    for (int i = 0; i < BENCHMARK_SAMPLES; ++i)
        samples[i] = (int)next_random(&state);
    samples[0] = 0;
    samples[1] = -1;
    samples[2] = INT_MIN;
    samples[3] = INT_MAX;
    samples[4] = (int)0x55555555u;
    samples[5] = (int)0xAAAAAAAAu;
    return benchmark_unary("bitCount", "grouped", "loop",
                           bitCount, bitCount_standard, samples);
}

int exp1_bang_benchmark(void)
{
    int samples[BENCHMARK_SAMPLES];
    uint32_t state = 0xC0FFEE01u;
    for (int i = 0; i < BENCHMARK_SAMPLES; ++i) {
        int value = (int)next_random(&state);
        samples[i] = i % 4 == 0 ? 0 : value;
    }
    const int edges[] = {0, 1, -1, INT_MIN, 0, INT_MAX, 3, -3};
    for (size_t i = 0; i < sizeof(edges) / sizeof(edges[0]); ++i)
        samples[i] = edges[i];
    /* 保留四分之一零值，其余覆盖正负数和INT_MIN，避免只测几乎全非零的输入。 */
    puts("bang inputs: 4096 values; 1024 zero and 3072 nonzero; first 8 cover sign/INT boundaries");
    return benchmark_unary("bang", "bitwise", "logical",
                           bang, bang_standard, samples);
}

int exp1_bitparity_benchmark(void)
{
    int samples[BENCHMARK_SAMPLES];
    uint32_t state = 0xC0FFEE01u;
    for (int i = 0; i < BENCHMARK_SAMPLES; ++i)
        samples[i] = (int)next_random(&state);
    /* 包含全零、全一、符号边界、交替位，以及任务书中的5和7。 */
    const int edges[] = {0, -1, INT_MIN, INT_MAX, 0x55555555,
                         (int)0xAAAAAAAAu, 5, 7};
    for (size_t i = 0; i < sizeof(edges) / sizeof(edges[0]); ++i)
        samples[i] = edges[i];
    puts("bitParity inputs: 4096 values; first 8 cover boundaries and taskbook examples");
    return benchmark_unary("bitParity", "folded", "loop",
                           bitParity, bitParity_standard, samples);
}

typedef struct {
    int first;
    int second;
} binary_benchmark_input;

static int time_binary(int (*volatile function)(int, int),
                       const binary_benchmark_input *samples, int repeats,
                       double *seconds, unsigned long long *checksum)
{
    clock_t begin = clock();
    if (begin == (clock_t)-1)
        return 1;
    unsigned long long sum = 0;
    /* 两个版本都逐次间接调用，计时包含相同方式的调用、遍历和累加。
       结果转为unsigned int后累加，bitMask返回的负数也按32位模式校验。 */
    for (int repeat = 0; repeat < repeats; ++repeat)
        for (int i = 0; i < BENCHMARK_SAMPLES; ++i)
            sum += (unsigned int)function(samples[i].first, samples[i].second);
    clock_t end = clock();
    if (end == (clock_t)-1 || end <= begin)
        return 1;
    *seconds = (double)(end - begin) / (double)CLOCKS_PER_SEC;
    *checksum = sum;
    return 0;
}

static int benchmark_binary(const char *name, const char *standard_name,
                            int (*restricted_function)(int, int),
                            int (*standard_function)(int, int),
                            const binary_benchmark_input *samples)
{
    int (*functions[2])(int, int) = {restricted_function, standard_function};
    const char *names[2] = {"bitwise", standard_name};
    unsigned long long sum_per_pass = 0;
    /* 先对同一批输入逐项比较；生成数据、校验和打印均不计入测量区间。 */
    for (int i = 0; i < BENCHMARK_SAMPLES; ++i) {
        int expected = standard_function(samples[i].first, samples[i].second);
        int got = restricted_function(samples[i].first, samples[i].second);
        if (got != expected) {
            fprintf(stderr, "%s mismatch at input %d: got=%d expected=%d\n",
                    name, i, got, expected);
            return 1;
        }
        sum_per_pass += (unsigned int)expected;
    }

    const unsigned long long calls =
        (unsigned long long)BENCHMARK_SAMPLES * BENCHMARK_REPEATS;
    const unsigned long long expected_sum = sum_per_pass * BENCHMARK_REPEATS;
    printf("%s timing: compiler=%s, clock=process CPU time\n", name, __VERSION__);
    printf("CLOCKS_PER_SEC=%ld seed=0xC0FFEE01 inputs=%d repeats=%d\n",
           (long)CLOCKS_PER_SEC, BENCHMARK_SAMPLES, BENCHMARK_REPEATS);
    printf("calls/round=%llu rounds=%d; indirect call and loop overhead included\n",
           calls, BENCHMARK_TRIALS);
    printf("correctness: %d/%d inputs PASS\n", BENCHMARK_SAMPLES, BENCHMARK_SAMPLES);
    for (int which = 0; which < 2; ++which) {
        double unused_seconds;
        unsigned long long warmup_sum;
        if (time_binary(functions[which], samples, 16,
                        &unused_seconds, &warmup_sum) != 0 ||
            warmup_sum != sum_per_pass * 16) {
            fprintf(stderr, "%s timing: %s warmup failed\n", name, names[which]);
            return 1;
        }
    }

    double timings[2][BENCHMARK_TRIALS];
    for (int trial = 0; trial < BENCHMARK_TRIALS; ++trial) {
        unsigned long long checksums[2];
        /* 奇偶轮交换测量顺序，每个版本在每一轮使用同一批输入。 */
        for (int pass = 0; pass < 2; ++pass) {
            int which = (trial + pass) % 2;
            if (time_binary(functions[which], samples, BENCHMARK_REPEATS,
                            &timings[which][trial], &checksums[which]) != 0) {
                fprintf(stderr, "%s timing: clock() failed or interval too short\n", name);
                return 1;
            }
            if (checksums[which] != expected_sum) {
                fprintf(stderr, "%s timing: %s checksum mismatch\n", name, names[which]);
                return 1;
            }
        }
        printf("round %d: bitwise=%.3f ms %s=%.3f ms checksums=%llu/%llu PASS\n",
               trial + 1, timings[0][trial] * 1000.0, standard_name,
               timings[1][trial] * 1000.0, checksums[0], checksums[1]);
    }

    double medians[2];
    for (int which = 0; which < 2; ++which) {
        medians[which] = benchmark_median(timings[which]);
        printf("median %-8s %.3f ms, %.3f ns/call; range %.3f..%.3f ms\n",
               names[which], medians[which] * 1000.0,
               medians[which] * 1e9 / (double)calls,
               timings[which][0] * 1000.0,
               timings[which][BENCHMARK_TRIALS - 1] * 1000.0);
    }
    printf("%s/bitwise median ratio=%.3f; checksum=%llu PASS\n",
           standard_name, medians[1] / medians[0], expected_sum);
    return 0;
}

int exp1_addok_benchmark(void)
{
    binary_benchmark_input samples[BENCHMARK_SAMPLES];
    uint32_t state = 0xC0FFEE01u;
    for (int i = 0; i < BENCHMARK_SAMPLES; ++i) {
        samples[i].first = (int)next_random(&state);
        samples[i].second = (int)next_random(&state);
    }
    const binary_benchmark_input edges[] = {
        {INT_MAX, 1}, {INT_MIN, -1}, {1, -1}, {0, 0},
        {INT_MAX, -1}, {INT_MIN, 1}, {INT_MAX, INT_MAX}, {INT_MIN, INT_MIN}
    };
    for (size_t i = 0; i < sizeof(edges) / sizeof(edges[0]); ++i)
        samples[i] = edges[i];
    puts("addOK inputs: 4096 pairs; first 8 replaced with overflow/sign boundaries");
    return benchmark_binary("addOK", "wide", addOK, addOK_standard, samples);
}

int exp1_bitmask_benchmark(void)
{
    binary_benchmark_input samples[BENCHMARK_SAMPLES];
    uint32_t state = 0xC0FFEE01u;
    for (int i = 0; i < BENCHMARK_SAMPLES; ++i) {
        samples[i].first = (int)(next_random(&state) & 31u);
        samples[i].second = (int)(next_random(&state) & 31u);
    }
    /* 前1024项包含全部合法highbit/lowbit组合，包含空区间和最高位边界。 */
    for (int i = 0; i < 1024; ++i) {
        samples[i].first = i / 32;
        samples[i].second = i % 32;
    }
    puts("bitMask inputs: all 1024 high/low pairs plus 3072 seeded pairs; positions 0..31");
    return benchmark_binary("bitMask", "loop", bitMask, bitMask_standard, samples);
}

typedef struct {
    int value;
    int n;
    int m;
} byteswap_benchmark_input;

static int time_byteswap(int (*volatile function)(int, int, int),
                         const byteswap_benchmark_input *samples, int repeats,
                         double *seconds, unsigned long long *checksum)
{
    clock_t begin = clock();
    if (begin == (clock_t)-1)
        return 1;
    unsigned long long sum = 0;
    /* 两版都使用同样的间接调用、输入遍历和无符号累加，避免移除重复调用。 */
    for (int repeat = 0; repeat < repeats; ++repeat)
        for (int i = 0; i < BENCHMARK_SAMPLES; ++i)
            sum += (unsigned int)function(samples[i].value, samples[i].n, samples[i].m);
    clock_t end = clock();
    if (end == (clock_t)-1 || end <= begin)
        return 1;
    *seconds = (double)(end - begin) / (double)CLOCKS_PER_SEC;
    *checksum = sum;
    return 0;
}

int exp1_byteswap_benchmark(void)
{
    byteswap_benchmark_input samples[BENCHMARK_SAMPLES];
    uint32_t state = 0xC0FFEE01u;
    for (int i = 0; i < BENCHMARK_SAMPLES; ++i) {
        samples[i].value = (int)next_random(&state);
        samples[i].n = (i / 4) % 4;
        samples[i].m = i % 4;
    }
    const unsigned int patterns[] = {
        0u, 1u, 0xFFFFFFFFu, 0x80000000u, 0x7FFFFFFFu,
        0x12345678u, 0x55555555u, 0xAAAAAAAAu
    };
    /* 前128组覆盖8个边界数值的全部16种位置组合，包含n==m。 */
    for (size_t i = 0; i < sizeof(patterns) / sizeof(patterns[0]); ++i)
        for (int pair = 0; pair < 16; ++pair)
            samples[16 * i + (size_t)pair].value = (int)patterns[i];

    unsigned long long sum_per_pass = 0;
    /* 逐项检查放在计时之外，之后每轮也核对校验和。 */
    for (int i = 0; i < BENCHMARK_SAMPLES; ++i) {
        int expected = byteSwap_standard(samples[i].value, samples[i].n, samples[i].m);
        int got = byteSwap(samples[i].value, samples[i].n, samples[i].m);
        if (got != expected) {
            fprintf(stderr, "byteSwap mismatch at input %d: x=0x%08X n=%d m=%d "
                    "got=0x%08X expected=0x%08X\n", i,
                    (unsigned int)samples[i].value, samples[i].n, samples[i].m,
                    (unsigned int)got, (unsigned int)expected);
            return 1;
        }
        sum_per_pass += (unsigned int)expected;
    }

    int (*functions[2])(int, int, int) = {byteSwap, byteSwap_standard};
    const char *names[2] = {"bitwise", "array"};
    const unsigned long long calls =
        (unsigned long long)BENCHMARK_SAMPLES * BENCHMARK_REPEATS;
    const unsigned long long expected_sum = sum_per_pass * BENCHMARK_REPEATS;
    puts("byteSwap inputs: 4096 triples; first 128 cover 8 boundary values x all 16 n/m pairs");
    puts("byteSwap positions: n,m=0..3; each pair appears 256 times; includes n==m");
    printf("byteSwap timing: compiler=%s, clock=process CPU time\n", __VERSION__);
    printf("CLOCKS_PER_SEC=%ld seed=0xC0FFEE01 inputs=%d repeats=%d\n",
           (long)CLOCKS_PER_SEC, BENCHMARK_SAMPLES, BENCHMARK_REPEATS);
    printf("calls/round=%llu rounds=%d; indirect call and loop overhead included\n",
           calls, BENCHMARK_TRIALS);
    printf("correctness: %d/%d inputs PASS\n", BENCHMARK_SAMPLES, BENCHMARK_SAMPLES);

    for (int which = 0; which < 2; ++which) {
        double unused_seconds;
        unsigned long long warmup_sum;
        if (time_byteswap(functions[which], samples, 16,
                          &unused_seconds, &warmup_sum) != 0 ||
            warmup_sum != sum_per_pass * 16) {
            fprintf(stderr, "byteSwap timing: %s warmup failed\n", names[which]);
            return 1;
        }
    }

    double timings[2][BENCHMARK_TRIALS];
    for (int trial = 0; trial < BENCHMARK_TRIALS; ++trial) {
        unsigned long long checksums[2];
        /* 每轮两版使用同一批输入，奇偶轮交替先测哪一版。 */
        for (int pass = 0; pass < 2; ++pass) {
            int which = (trial + pass) % 2;
            if (time_byteswap(functions[which], samples, BENCHMARK_REPEATS,
                              &timings[which][trial], &checksums[which]) != 0) {
                fprintf(stderr, "byteSwap timing: clock() failed or interval too short\n");
                return 1;
            }
            if (checksums[which] != expected_sum) {
                fprintf(stderr, "byteSwap timing: %s checksum mismatch\n", names[which]);
                return 1;
            }
        }
        printf("round %d: bitwise=%.3f ms array=%.3f ms checksums=%llu/%llu PASS\n",
               trial + 1, timings[0][trial] * 1000.0,
               timings[1][trial] * 1000.0, checksums[0], checksums[1]);
    }

    double medians[2];
    for (int which = 0; which < 2; ++which) {
        medians[which] = benchmark_median(timings[which]);
        printf("median %-8s %.3f ms, %.3f ns/call; range %.3f..%.3f ms\n",
               names[which], medians[which] * 1000.0,
               medians[which] * 1e9 / (double)calls,
               timings[which][0] * 1000.0,
               timings[which][BENCHMARK_TRIALS - 1] * 1000.0);
    }
    printf("array/bitwise median ratio=%.3f; checksum=%llu PASS\n",
           medians[1] / medians[0], expected_sum);
    return 0;
}

/* 原GoogleTest的结构布局、截断/空输入、最长字符串检查改为普通C断言。 */
static void storage_checks(void)
{
    assert(sizeof(student) == 216);
    assert(offsetof(student, age) == 8);
    assert(offsetof(student, score) == 12);
    assert(offsetof(student, remark) == 16);
    student original[5] = {
        {"LiMing", 20, 85.0f, "self"}, {"Alice", 19, 90.5f, "ok"},
        {"Bob", 21, 76.0f, "lab"}, {"Chen", 20, 88.0f, "C"},
        {"Eve", 18, 95.0f, "WSL"}
    };
    student restored[5] = {0};
    char message[sizeof(original)] = {0};
    int first = pack_student_bytebybyte(original, 2, message);
    int second = pack_student_whole(original + 2, 3, message + first);
    assert(first == 33 && second == 41);
    assert(restore_student(message, first + second, restored) == 5);
    const unsigned char prefix[] = {0x4c,0x69,0x4d,0x69,0x6e,0x67,0,
        0x14,0,0,0,0xaa,0x42,0x73,0x65,0x6c,0x66,0};
    assert(memcmp(message, prefix, sizeof(prefix)) == 0);
    for (int i = 0; i < 5; ++i) assert(same_student(&original[i], &restored[i]));
    assert(restore_student(message, first + second - 1, restored) == -1);
    assert(restore_student(NULL, 0, NULL) == 0);
    assert(restore_student(message, -1, restored) == -1);
    assert(restore_student(NULL, 1, restored) == -1);
    assert(restore_student(message, 1, NULL) == -1);
    char malformed[] = {'A', 'B', 'C'};
    assert(restore_student(malformed, sizeof(malformed), restored) == -1);
    student longest = {0};
    memset(longest.name, 'N', sizeof(longest.name) - 1);
    memset(longest.remark, 'R', sizeof(longest.remark) - 1);
    longest.age = 20;
    longest.score = 85.0f;
    int length = pack_student_whole(&longest, 1, message);
    assert(length == 214);
    assert(restore_student(message, length, restored) == 1);
    assert(same_student(&longest, &restored[0]));
    puts("storage layout, round-trip and boundary checks: PASS");
}

static void bitops_examples(void)
{
    assert(absVal(-123) == 123);
    assert(negate(123) == -123);
    assert(bitAnd(6, 3) == 2);
    assert(bitOr(6, 3) == 7);
    assert(bitXor(6, 3) == 5);
    assert(isTmax(INT_MAX) == 1 && isTmax(-1) == 0);
    assert(bitCount(-1) == 32 && bitCount(INT_MIN) == 1);
    assert(bitMask(5, 3) == 0x38);
    assert(bitMask(31, 0) == -1 && bitMask(31, 31) == INT_MIN);
    assert(bitMask(0, 0) == 1 && bitMask(2, 5) == 0);
    assert(addOK(INT_MAX, 1) == 1 && addOK(INT_MIN, -1) == 1);
    assert(addOK(1, -1) == 0);
    assert(byteSwap(0x12345678, 1, 3) == 0x56341278);
    assert(byteSwap(0x12345678, 0, 0) == 0x12345678);
    assert(byteSwap(0x12345678, 0, 3) == 0x78345612);
    assert(bang(3) == 0 && bang(0) == 1 && bang(INT_MIN) == 0);
    assert(bitParity(5) == 0 && bitParity(7) == 1);
    puts("bit operations examples and boundaries: PASS");
}

int main(int argc, char **argv)
{
    if (argc == 1) {
        if (exp1_storage_demo()) return 1;
        bitops_examples();
        return exp1_bitops_demo();
    }
    if (argc != 2) return 2;
    if (strcmp(argv[1], "--storage") == 0) return exp1_storage_demo();
    if (strcmp(argv[1], "--bitops") == 0) return exp1_bitops_demo();
    if (strcmp(argv[1], "--examples") == 0) { bitops_examples(); return 0; }
    if (strcmp(argv[1], "--check") == 0) {
        storage_checks(); bitops_examples(); return exp1_bitops_demo();
    }
    if (strcmp(argv[1], "--benchmark-bitcount") == 0) return exp1_bitcount_benchmark();
    if (strcmp(argv[1], "--benchmark-bitmask") == 0) return exp1_bitmask_benchmark();
    if (strcmp(argv[1], "--benchmark-addok") == 0) return exp1_addok_benchmark();
    if (strcmp(argv[1], "--benchmark-byteswap") == 0) return exp1_byteswap_benchmark();
    if (strcmp(argv[1], "--benchmark-bang") == 0) return exp1_bang_benchmark();
    if (strcmp(argv[1], "--benchmark-bitparity") == 0) return exp1_bitparity_benchmark();
    fprintf(stderr, "Use --storage, --bitops, --examples, --check or --benchmark-{bitcount,bitmask,addok,byteswap,bang,bitparity}\n");
    return 2;
}
