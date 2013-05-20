#define ASM_FILE
#include <arch/gdt_manager.hh>
#include <syscall.hh>

.global syscall_table

.global syscall_entry
syscall_entry:
  push %fs
  push %ds
  push %eax
  movw $KERNEL_DATA_SEL, %ax
  movw %ax, %ds
  movw $KERNEL_CPU_DATA_SEL, %ax
  movw %ax, %fs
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
  pop %fs
  iret
