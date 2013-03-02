.global k_entry

/* we suppose that kernel has a maximum size of 256 KB */
k_entry:
/* multiboot info: ebx, magic: eax */
  mov %eax, %ecx

/* init page directory */
  mov $0x0, %eax
  mov $0x40004, %edi

1:
  stosl
  cmp $0x41000, %edi
  jne 1b

  movl $0x40000, %eax
  movl $0x41007, (%eax)
  movl $0x40C00, %eax
  movl $0x41007, (%eax)

/* init page table */
  mov $0x7, %eax
  mov $0x41000, %edi

2:
  stosl
  add $0x1000, %eax
  cmp $0x42000, %edi
  jne 2b

/* enable paging */
  movl $0x40000, %eax
  movl %eax, %cr3
  mov %cr0, %eax
  orl $0x80000000, %eax
  movl %eax, %cr0
  mov $upper, %eax
  jmp *%eax
upper:

/* set the new stack */
  mov $0xC0044FFF, %esp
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

  cli
end:
  hlt
  jmp end

