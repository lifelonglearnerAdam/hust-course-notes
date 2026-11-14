#include "grades.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* 汇编使用这些偏移；布局不符时编译失败，避免访问错字段。 */
_Static_assert(sizeof(short) == 2, "Expected 16-bit short");
_Static_assert(offsetof(exp2_student, scores) == 20, "scores offset must be 20");
_Static_assert(offsetof(exp2_student, average) == 36, "average offset must be 36");
_Static_assert(sizeof(exp2_student) == 38, "student stride must be 38");

void exp2_average_c(exp2_student *students, size_t count)
{
    for (size_t i = 0; i < count; ++i) {
        int sum = 0;
        for (size_t course = 0; course < 8; ++course)
            sum += students[i].scores[course];
        students[i].average = (short)(sum / 8);
    }
}

int exp2_sort_bubble(exp2_student *students, size_t count)
{
    for (size_t end = count; end > 1; --end) {
        for (size_t i = 1; i < end; ++i) {
            if (students[i - 1].average < students[i].average) {
                exp2_student temporary = students[i - 1];
                students[i - 1] = students[i];
                students[i] = temporary;
            }
        }
    }
    return 0;
}

static void merge_range(exp2_student *students, exp2_student *temporary,
                        size_t begin, size_t end)
{
    if (end - begin < 2)
        return;
    size_t middle = begin + (end - begin) / 2;
    merge_range(students, temporary, begin, middle);
    merge_range(students, temporary, middle, end);
    /* 两半已分别排好；边界也有序时省掉复制和合并。 */
    if (students[middle - 1].average >= students[middle].average)
        return;
    size_t left = begin, right = middle, output = begin;
    while (left < middle && right < end) {
        if (students[left].average >= students[right].average)
            temporary[output++] = students[left++];
        else
            temporary[output++] = students[right++];
    }
    while (left < middle)
        temporary[output++] = students[left++];
    while (right < end)
        temporary[output++] = students[right++];
    memcpy(students + begin, temporary + begin,
           (end - begin) * sizeof(*students));
}

int exp2_sort_merge(exp2_student *students, size_t count)
{
    if (count < 2)
        return 0;
    if (count > SIZE_MAX / sizeof(*students))
        return 1;
    exp2_student *temporary = malloc(count * sizeof(*temporary));
    if (temporary == NULL)
        return 1;
    merge_range(students, temporary, 0, count);
    free(temporary);
    return 0;
}
