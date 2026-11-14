.text
.globl calculate_average_asm
.type calculate_average_asm, @function

calculate_average_asm:
# rdi：学生数组首地址；esi：学生人数
testl %esi, %esi
jle .Ldone

movl $8, %r8d

.Lstudent:
xorl %eax, %eax              # total = 0
xorl %ecx, %ecx              # j = 0

.Lcourse:
movswl 20(%rdi,%rcx,2), %edx # 读取当前学生的 scores[j]
addl %edx, %eax              # total += scores[j]
incl %ecx                   # j++
cmpl $8, %ecx
jl .Lcourse                 # j < 8，继续累加

cltd                        # 为有符号除法准备 edx:eax
idivl %r8d                  # total / 8，商放在 eax
movw %ax, 36(%rdi)          # 保存到 average，只写2字节

addq $38, %rdi              # 指向下一个学生
decl %esi                   # 剩余人数减1
jnz .Lstudent

.Ldone:
ret

.size calculate_average_asm, .-calculate_average_asm
.section .note.GNU-stack,"",@progbits
