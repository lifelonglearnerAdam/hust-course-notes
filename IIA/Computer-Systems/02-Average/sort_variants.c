#include "grades.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* 在已排好的降序前缀中找第一个严格小于 key 的位置。
 * 跳过相等项才能保留输入次序；重叠区间的移动用 memmove。 */
int exp2_sort_binary_insertion(exp2_student *students, size_t count)
{
    if (count > SIZE_MAX / sizeof(*students))
        return 1;
    for (size_t i = 1; i < count; ++i) {
        short key = students[i].average;
        if (students[i - 1].average >= key)
            continue;
        size_t lo = 0, hi = i;
        while (lo < hi) {
            size_t mid = lo + (hi - lo) / 2;
            if (students[mid].average >= key)
                lo = mid + 1;
            else
                hi = mid;
        }
        exp2_student item = students[i];
        memmove(students + lo + 1, students + lo, (i - lo) * sizeof(item));
        students[lo] = item;
    }
    return 0;
}

int exp2_sort_counting(exp2_student *students, size_t count)
{
    if (count < 2)
        return 0;
    if (count > SIZE_MAX / sizeof(*students))
        return 1;
    enum { BUCKETS = 101 };
    size_t next[BUCKETS] = {0};
    int ordered = 1;
    for (size_t i = 0; i < count; ++i) {
        int key = students[i].average;
        /* 接口接受整个 short 值域，不能把越界值截成 0 或 100。 */
        if (key < 0 || key >= BUCKETS)
            return exp2_sort_merge(students, count);
        ++next[key];
        if (i && students[i - 1].average < key)
            ordered = 0;
    }
    if (ordered)
        return 0;
    exp2_student *output = malloc(count * sizeof(*output));
    if (!output)
        return 1;
    size_t offset = 0;
    for (int key = BUCKETS - 1; key >= 0; --key) {
        size_t frequency = next[key];
        next[key] = offset;
        offset += frequency;
    }
    /* 按原次序填入各分数的连续区间，移动整条记录。 */
    for (size_t i = 0; i < count; ++i)
        output[next[students[i].average]++] = students[i];
    memcpy(students, output, count * sizeof(*students));
    free(output);
    return 0;
}
