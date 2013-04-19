#define ASM_FILE
#include <syscall.hh>

.global syscall_table

.global syscall_entry
syscall_entry:
  push %ds
  push %eax
  movw $0x10, %ax
  movw %ax, %ds
  pop %eax

  push %ebp
  push %edi
  push %esi
  push %edx
  push %ecx
  push %ebx

  cmpl $SYSCALL_NUMBER, %eax
  jae err
  movl syscall_table(, %eax, 4), %ebx
  cmpl $0, %ebx
  je err

  call *%ebx
  jmp syscall_ret

err:
  mov $-1, %eax

syscall_ret:
  pop %ebx
  pop %ecx
  pop %edx
  pop %esi
  pop %edi
  pop %ebp
  pop %ds
  iret
