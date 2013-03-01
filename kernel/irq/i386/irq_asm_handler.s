/*
 * File: irq_asm_handler_.S
 * Author: Julien Freche <julien.freche@lse.epita.fr> 
 *
 * Description: Asm code that handle irqs
 *
 */

.macro dump_regs
  push %gs
  push %fs
  push %es
  push %ds
  push %ebp
  push %edi
  push %esi
  push %edx
  push %ecx
  push %ebx
  push %eax
.endm

.macro restore_regs
  pop %eax
  pop %ebx
  pop %ecx
  pop %edx
  pop %esi
  pop %edi
  pop %ebp
  pop %ds
  pop %es
  pop %fs
  pop %gs
.endm

#define IRQ_ASM_HANDLER(Name, Num, Instr)  \
.globl Name;                               \
Name:;                                     \
  Instr;                                   \
  dump_regs;                               \
  push $Num;                               \
  push %esp;                               \
  call idtDispatcher;                      \
  add $8, %esp;                            \
  restore_regs;                            \
  add $4, %esp;                            \
  iret
#include "irq_asm_handler.def"
#undef IRQ_ASM_HANDLER
