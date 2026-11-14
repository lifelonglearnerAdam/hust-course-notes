    .text
    .globl exp2_average_asm
    .type exp2_average_asm, @function
# System V AMD64: rdi为数组首地址，rsi为人数。每人38字节。
# 基础汇编版保留课程内循环，以及有符号除法。
exp2_average_asm:
    testq %rsi, %rsi
    je .Laverage_done
    movl $8, %r9d
.Laverage_student:
    xorl %eax, %eax
    xorl %r8d, %r8d
.Laverage_course:
    movswl 20(%rdi,%r8,2), %ecx
    addl %ecx, %eax
    incq %r8
    cmpq $8, %r8
    jne .Laverage_course
    cltd
    idivl %r9d
    movw %ax, 36(%rdi)
    addq $38, %rdi
    decq %rsi
    jne .Laverage_student
.Laverage_done:
    ret
    .size exp2_average_asm, .-exp2_average_asm

    .globl exp2_average_unrolled
    .type exp2_average_unrolled, @function
# 优化版：累加值放寄存器；固定8项展开，消除内层计数/比较/跳转。
# 负和先加7再算术右移3位，使结果与C的有符号除8向零截断一致。
exp2_average_unrolled:
    testq %rsi, %rsi
    je .Lunrolled_done
.Lunrolled_student:
    movswl 20(%rdi), %eax
    movswl 22(%rdi), %ecx
    addl %ecx, %eax
    movswl 24(%rdi), %ecx
    addl %ecx, %eax
    movswl 26(%rdi), %ecx
    addl %ecx, %eax
    movswl 28(%rdi), %ecx
    addl %ecx, %eax
    movswl 30(%rdi), %ecx
    addl %ecx, %eax
    movswl 32(%rdi), %ecx
    addl %ecx, %eax
    movswl 34(%rdi), %ecx
    addl %ecx, %eax
    cltd
    andl $7, %edx
    addl %edx, %eax
    sarl $3, %eax
    movw %ax, 36(%rdi)
    addq $38, %rdi
    decq %rsi
    jne .Lunrolled_student
.Lunrolled_done:
    ret
    .size exp2_average_unrolled, .-exp2_average_unrolled
    .section .note.GNU-stack,"",@progbits
