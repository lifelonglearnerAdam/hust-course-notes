#ifndef LAB1_H
#define LAB1_H

/* 实验一任务书定义；两个任务共用这一个头文件。 */
typedef struct exp1_student {
    char name[8];
    short age;
    float score;
    char remark[200];
} student;

int pack_student_bytebybyte(student *s, int sno, char *buf);
int pack_student_whole(student *s, int sno, char *buf);
int restore_student(char *buf, int len, student *s);
int absVal(int x);
int negate(int x);
int bitAnd(int x, int y);
int bitOr(int x, int y);
int bitXor(int x, int y);
int isTmax(int x);
int bitCount(int x);
int bitMask(int highbit, int lowbit);
int addOK(int x, int y);
int byteSwap(int x, int n, int m);
int bang(int x);
int bitParity(int x);
#endif
