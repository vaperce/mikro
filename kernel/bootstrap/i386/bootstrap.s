#include <x86/paging_macro.hh>

.global k_entry

/* we suppose that kernel has a maximum size of 256 KB */
k_entry:
/* multiboot info: ebx, magic: eax */
  mov %eax, %ecx

/* clean .bss */
  mov $0x0, %eax
  mov $VIRT2PHYS(_sbss), %edi

1:
  stosl
  cmp $VIRT2PHYS(_ebss), %edi
  jne 1b

/* init page directory */
  mov $0x0, %eax
  mov $VIRT2PHYS(_bootpdt + 0x4), %edi

2:
  stosl
  cmp $VIRT2PHYS(_bootpdt + 0x1000), %edi
  jne 2b

  movl $VIRT2PHYS(_bootpdt), %eax
  movl $VIRT2PHYS(_bootpt_entry), (%eax)
  movl $VIRT2PHYS(_bootpdt + (KERNEL_AS_BEGIN >> 20)), %eax
  movl $VIRT2PHYS(_bootpt_entry), (%eax)

/* init page table */
  mov $0x7, %eax
  mov $VIRT2PHYS(_bootpt), %edi

3:
  stosl
  add $0x1000, %eax
  cmp $VIRT2PHYS(_bootpt + 0x1000), %edi
  jne 3b

/* enable paging */
  movl $VIRT2PHYS(_bootpdt), %eax
  movl %eax, %cr3
  mov %cr0, %eax
  orl $0x80000000, %eax
  movl %eax, %cr0
  mov $upper, %eax
  jmp *%eax
upper:

/* set the new stack */
  mov $(_bootstack + KERNEL_AS_BEGIN), %esp
  push %ebx
  push %ecx

  mov  $start_ctors, %ebx             # call the constructors
  jmp  2f
1:
  call *(%ebx)
  add  $4, %ebx
2:
  cmp  $end_ctors, %ebx
  jb   1b

	call k_main	# kernel entry point

  mov  $end_dtors, %ebx               # call the destructors
  jmp  4f
3:
  sub  $4, %ebx
  call *(%ebx)
4:
  cmp  $start_dtors, %ebx
  ja   3b

/* call finalize to execute every callbacks */
  push $0
  call __cxa_finalize
  add $4, %esp

  cli
end:
  hlt
  jmp end

