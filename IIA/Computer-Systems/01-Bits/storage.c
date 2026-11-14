#include "lab.h"

#include <float.h>
#include <string.h>

_Static_assert(sizeof(short) == 2, "This experiment requires a 2-byte short");
_Static_assert(sizeof(float) == 4 && FLT_RADIX == 2 && FLT_MANT_DIG == 24
               && FLT_MAX_EXP == 128, "This experiment requires binary32 float");

/* 逐字节压缩：把 sno 个学生的有效内容，按字段顺序紧密写入 buf。
 * s：从哪个学生开始读取；sno：处理几个人；buf：从哪里开始写入。
 * 返回值：这次总共写入多少字节。
 * 调用者要保证姓名、备注以 '\0' 结束，而且 buf 的空间足够。
 */
int pack_student_bytebybyte(student *s, int sno, char *buf)
{
    /* buf 记住起点；p 指向下一个待写位置。开始时两者指向同一处。 */
    char *p = buf;
    /* 每轮处理一个学生。s[i] 就是本次传入数组的第 i 个学生。 */
    for (int i = 0; i < sno; ++i) {
        /* strlen 不包含结束符，所以加 1，保留用于解压的字符串边界。 */
        size_t name_len = strlen(s[i].name) + 1;
        size_t remark_len = strlen(s[i].remark) + 1;
        /* 用字节指针查看数值的原始表示；其中值为 00 的字节也要保留。 */
        const unsigned char *age_bytes = (const unsigned char *)&s[i].age;
        const unsigned char *score_bytes = (const unsigned char *)&s[i].score;

        /* 1. 逐字节写姓名及 '\0'，跳过 name 数组尾部未用的空间。
         * *p++ = ... 表示先写入 p 指向的位置，再把 p 向后移 1 字节。
         */
        for (size_t j = 0; j < name_len; ++j)
            *p++ = s[i].name[j];
        /* 2. 逐字节写年龄：本实验的 short 占 2 字节。 */
        for (size_t j = 0; j < sizeof(s[i].age); ++j)
            *p++ = (char)age_bytes[j];
        /* 3. 逐字节写分数：本实验的 float 占 4 字节。 */
        for (size_t j = 0; j < sizeof(s[i].score); ++j)
            *p++ = (char)score_bytes[j];
        /* 4. 逐字节写备注及 '\0'，下一人接着写，不插入对齐填充。 */
        for (size_t j = 0; j < remark_len; ++j)
            *p++ = s[i].remark[j];
    }
    /* p 在最后一个已写字节之后；两个 char 指针相减得到已写字节数。 */
    return (int)(p - buf);
}

/* 整体压缩：存储顺序与上面的逐字节版本相同。
 * 字符串用 strcpy；年龄、分数分别用一条 memcpy 语句复制全部字节。
 */
int pack_student_whole(student *s, int sno, char *buf)
{
    char *p = buf;
    for (int i = 0; i < sno; ++i) {
        /* strcpy 包含结束符；每复制一个字段，都把 p 移到下一空位置。 */
        strcpy(p, s[i].name);
        p += strlen(s[i].name) + 1;
        /* 紧凑地址可能未对齐；memcpy 可安全复制数值的原始字节。 */
        memcpy(p, &s[i].age, sizeof(s[i].age));
        p += sizeof(s[i].age);
        memcpy(p, &s[i].score, sizeof(s[i].score));
        p += sizeof(s[i].score);
        strcpy(p, s[i].remark);
        p += strlen(s[i].remark) + 1;
    }
    return (int)(p - buf);
}

/* 解压：按姓名、年龄、分数、备注的顺序，还原 buf 中 len 字节的数据。
 * 成功返回恢复人数；数据不完整或格式错误时返回 -1，此前的记录可能已恢复。
 * 只依据传入参数判断人数，不依赖 N 等全局信息；len 为 0 时返回 0。
 * 接口没有目标数组容量参数，调用者必须为 s 提供足够空间。
 */
int restore_student(char *buf, int len, student *s)
{
    if (len < 0)
        return -1;
    if (len == 0)
        return 0;
    if (buf == NULL || s == NULL)
        return -1;

    /* p 记录读到哪里；remaining 记录剩余字节数；count 记录已恢复人数。 */
    const char *p = buf;
    size_t remaining = (size_t)len;
    int count = 0;
    while (remaining != 0) {
        /* 先还原一个临时学生，所有字段读取成功后再写入目标数组。 */
        student item = {0};
        /* 1. 在剩余范围内找姓名的结束符，避免读取超出有效数据。 */
        const char *end = memchr(p, '\0', remaining);
        if (end == NULL)
            return -1;
        size_t name_len = (size_t)(end - p) + 1;
        if (name_len > sizeof(item.name))
            return -1;
        memcpy(item.name, p, name_len);
        p += name_len;
        remaining -= name_len;

        /* 2、3. 年龄和分数按固定字节数读取，不能遇到 00 就停止。 */
        if (remaining < sizeof(item.age) + sizeof(item.score))
            return -1;
        memcpy(&item.age, p, sizeof(item.age));
        p += sizeof(item.age);
        remaining -= sizeof(item.age);
        memcpy(&item.score, p, sizeof(item.score));
        p += sizeof(item.score);
        remaining -= sizeof(item.score);

        /* 4. 读取备注，包含结束符；读完就到下一人的起点。 */
        end = memchr(p, '\0', remaining);
        if (end == NULL)
            return -1;
        size_t remark_len = (size_t)(end - p) + 1;
        if (remark_len > sizeof(item.remark))
            return -1;
        memcpy(item.remark, p, remark_len);
        p += remark_len;
        remaining -= remark_len;

        /* 保存当前完整记录，再把已恢复人数加 1。 */
        s[count++] = item;
    }
    return count;
}

