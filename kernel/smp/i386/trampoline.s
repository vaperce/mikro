#include <x86/trampoline.hh>

.code16
.global trampoline_start
trampoline_start:

  movl $42, %eax
1:
  jmp 1b

.global trampoline_end
trampoline_end:
