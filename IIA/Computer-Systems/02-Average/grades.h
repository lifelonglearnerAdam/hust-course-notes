#ifndef EXP2_GRADES_H
#define EXP2_GRADES_H

#include <stddef.h>


typedef struct {
    char name[8];
    char sid[11];
    short scores[8];
    short average;
} exp2_student;

/* 三种实现接口相同；只写average，其余字段不变。count=0允许空指针。 */
void exp2_average_c(exp2_student *students, size_t count);
void exp2_average_asm(exp2_student *students, size_t count);
void exp2_average_unrolled(exp2_student *students, size_t count);

/* 降序、同分保持原顺序；归并版分配临时数组失败时返回1且不改原数组。 */
int exp2_sort_bubble(exp2_student *students, size_t count);
int exp2_sort_merge(exp2_student *students, size_t count);
int exp2_sort_binary_insertion(exp2_student *students, size_t count);
int exp2_sort_counting(exp2_student *students, size_t count);
int exp2_grades_demo(void);
int exp2_grades_benchmark(void);

#endif
