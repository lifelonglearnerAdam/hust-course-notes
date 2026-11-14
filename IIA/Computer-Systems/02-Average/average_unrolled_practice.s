.text
.globl calculate_average_unrolled
.type calculate_average_unrolled, @function

calculate_average_unrolled:
testl %esi, %esi
jle .Lunrolled_done
movl $8, %r8d

.Lunrolled_student:
# 八门成绩的偏移依次为 20、22、24……34
movswl 20(%rdi), %eax

movswl 22(%rdi), %edx
addl %edx, %eax

movswl 24(%rdi), %edx
addl %edx, %eax

movswl 26(%rdi), %edx
addl %edx, %eax

movswl 28(%rdi), %edx
addl %edx, %eax

movswl 30(%rdi), %edx
addl %edx, %eax

movswl 32(%rdi), %edx
addl %edx, %eax

movswl 34(%rdi), %edx
addl %edx, %eax

# 与基础版相同：除以8，保存平均分
cltd
  idivl %r8d
movw %ax, 36(%rdi)

  addq $38, %rdi
  decl %esi
  jnz .Lunrolled_student

  .Lunrolled_done:
  ret

  .size calculate_average_unrolled, .-calculate_average_unrolled
  .section .note.GNU-stack,"",@progbits
