#include <stdio.h>
#include <stddef.h>
#include <time.h>
#include <stdlib.h>
typedef struct {
  char name[8];
  char sid[11];
  short scores[8];
  short average;
} Student;
void calculate_average_asm(Student students[], int count);
void calculate_average_unrolled(Student students[], int count);
void calculate_average(Student students[], int count) {
  for (int i = 0; i < count; i++) {
    int total = 0;
    for (int j = 0; j < 8; j++) {
      total += students[i].scores[j];
    }
    students[i].average = total / 8;
  }
}

void print_students(const Student students[], int count) {
  for (int i = 0; i < count; i++) {
    printf("%s %s ", students[i].name, students[i].sid);
    for (int j = 0; j < 8; ++j) {
      printf("%d ", students[i].scores[j]);
    }
    printf("%d\n", students[i].average);
  }
}
void sort_students(Student students[], int count) {
  for (int i = count; i > 1; --i) {
    int flag = 0;
    for (int j = 0; j < i - 1; ++j) {
      if (students[j].average < students[j + 1].average) {
        Student temp = students[j];
        students[j] = students[j + 1];
        students[j + 1] = temp;
        flag = 1;
      }
    }
    if (flag == 0) break;
  }
}
// 合并 [begin, middle) 和 [middle, end) 两个已排序区间
static void merge_range(Student students[], Student temporary[], int begin, int end) {
  if (end - begin < 2) return;
  int middle = begin + (end - begin) / 2;
  merge_range(students, temporary,  begin, middle);
  merge_range(students, temporary, middle, end);

  int left = begin, right = middle, output = begin;
  while (left < middle && right < end) {
    if (students[left].average >= students[right].average)
      temporary[output++] = students[left++];
    else 
      temporary[output++] = students[right++];
  }
  while (left < middle) temporary[output++] = students[left++];
  while (right < end) temporary[output++] = students[right++];

  for (int i = begin; i < end; ++i) students[i] = temporary[i];
}
void sort_students_merge(Student students[], int count) {
  if (count < 2) return;
  Student *temporary = malloc((size_t)count * sizeof *temporary);
  if (temporary == NULL) {
    printf("内存分配失败\n");
    exit(1);
  }
  merge_range(students, temporary, 0, count);
  free(temporary);
}
static int is_sorted_descending(const Student students[], int count) {
  for (int i = 1; i < count; i++)
    if (students[i - 1].average < students[i].average) return 0;
  return 1;
}

void benchmark_sort(const char *name, void (*function)(Student[], int)) {
  enum { N = 10000, REPEAT = 3 };
  static Student source[N], work[N];

  for (int i = 0; i < N; i++)
    source[i].average = (i * 37) % 101;

  void (*volatile run)(Student[], int) = function;
  double total = 0;

  for (int repeat = 0; repeat < REPEAT; repeat++) {
    for (int i = 0; i < N; i++) work[i] = source[i];

    clock_t start = clock();
    run(work, N);
    clock_t end = clock();

    total += (double)(end - start) / CLOCKS_PER_SEC;
    if (!is_sorted_descending(work, N)) {
      printf("%s：第 %d 轮结果错误\n", name, repeat + 1);
      return;
    }
  }
  printf("%s：平均 %.6f 秒\n", name, total / REPEAT);
}
void benchmark_average(const char *name, void (*function)(Student[], int)) {
  enum { N = 10000, REPEAT = 1000};
  static Student data[N];

  // 固定生成规则，确保每个版本拿到相同的成绩。
  for (int i = 0; i < N; ++i) {
    for (int j = 0; j < 8; ++j) {
      data[i].scores[j] = (i * 13 + j * 7) % 101;
    }
    data[i].average = 0;
  }

  // 每次都通过这个函数指针调用，避免重复计算被编译器消掉。
  void (*volatile run)(Student[], int) = function;

  clock_t start = clock();
  for (int repeat = 0; repeat < REPEAT; repeat++) {
    run(data, N);
  }
  clock_t end = clock();

  long checksum = 0;
  for (int i = 0; i < N; i++) {
    checksum += data[i].average;
  }

  double seconds = (double)(end - start) / CLOCKS_PER_SEC;
  printf("%s: %.6f s, 平均分校验和: %ld\n", name, seconds, checksum);
}
int main(void) {
  Student students[] = {
    {"Zimo", "[student-id removed]", {80, 90, 75, 85, 60, 95, 88, 79}, 0},
    {"Li", "[student-id removed]", {90, 90, 90, 90, 90, 90, 90, 90}, 0},
    {"Wang", "[student-id removed]", {70, 70, 70, 70, 70, 70, 70, 70}, 0}
  };
  printf("一个学生占%zu bytes\n", sizeof(Student));
  printf("scores的偏移:%zu bytes\n", offsetof(Student, scores));
  printf("average的偏移:%zu bytes\n", offsetof(Student, average));
  clock_t start, end;
  start = clock();
  calculate_average_unrolled(students, 3);

  end = clock();
  double average_seconds = (double)(end - start) / CLOCKS_PER_SEC;

  printf("排序前：\n");
  print_students(students, 3);
  start = clock();
  sort_students(students, 3);
  end = clock();
  double sort_seconds = (double)(end - start) / CLOCKS_PER_SEC;

  printf("排序后：\n");
  print_students(students, 3);

  printf("平均分计算耗时：%.9f 秒\n", average_seconds);
  printf("排序耗时：%.9f 秒\n", sort_seconds);
  printf("\n=== 平均分性能比较 ===\n");
  benchmark_average("C 版", calculate_average);
  benchmark_average("基础汇编", calculate_average_asm);
  benchmark_average("展开汇编", calculate_average_unrolled);
  printf("\n=== 排序性能比较 ===\n");
  benchmark_sort("冒泡排序", sort_students);
  benchmark_sort("归并排序", sort_students_merge);
  return 0;
}
