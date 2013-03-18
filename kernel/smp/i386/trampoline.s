#include <x86/trampoline.hh>

#define RELOC_ADDR(x) (x - trampoline_start + TR_START_AP_ADDR_PHYS)

.code16
.global trampoline_start
trampoline_start:

  # Load the gdt 
  cli
  lgdt RELOC_ADDR(.gdtp)

  # Init protected mode
  mov %cr0, %eax
  or $1, %ax
  mov %eax, %cr0
  jmp 2f
2:

  mov $0x10, %ax
  mov %ax, %ds
  mov %ax, %fs
  mov %ax, %gs
  mov %ax, %es
  mov %ax, %ss

  ljmp $0x8, $RELOC_ADDR(protected)

.align 16

.gdt:
 .byte 0, 0, 0, 0, 0, 0, 0, 0
gdt_cs:
 .byte 0xFF, 0xFF, 0x0, 0x0, 0x0, 0b10011011, 0b11011111, 0x0
gdt_ds:
 .byte 0xFF, 0xFF, 0x0, 0x0, 0x0, 0b10010011, 0b11011111, 0x0
gdt_end:

.gdtp:
 .word 3 * 8 - 1 // Hard coded, won't change
 .long RELOC_ADDR(.gdt)

.align 16

.code32
protected:
  mov $84, %eax
  jmp protected

.global trampoline_end
trampoline_end:
