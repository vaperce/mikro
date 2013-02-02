#define	MAGIC		0x1badb002
#define FLAGS		0x7 /* PAGE_ALIGN | MEMORY_INFO | VIDEO_INFO */

.section .multiboot
	.align		4
	.long		MAGIC
	.long		FLAGS
	.long		-(MAGIC + FLAGS)

# reserve initial kernel stack space
.set STACKSIZE, 0x4000              # that is, 16k.
.comm stack, STACKSIZE, 32          # reserve 16k stack on a word boundary

.global k_entry

k_entry:
  mov   $(stack + STACKSIZE), %esp    # set up the stack

	push %ebx	/* multiboot info */
	push %eax	/* magic */

  mov  $start_ctors, %ebx             # call the constructors
  jmp  2f
1:
  call *(%ebx)
  add  $4, %ebx
2:
  cmp  $end_ctors, %ebx
  jb   1b

	call k_main	/* kernel entry point */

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
  
