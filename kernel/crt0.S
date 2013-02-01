#define	MAGIC		0x1badb002
#define FLAGS		0x7 /* PAGE_ALIGN | MEMORY_INFO | VIDEO_INFO */

.section .multiboot
	.align		4
	.long		MAGIC
	.long		FLAGS
	.long		-(MAGIC + FLAGS)

.global k_entry

k_entry:

	push %ebx	/* multiboot info */
	push %eax	/* magic */
	call k_main	/* kernel entry point */

  cli
end:
  hlt
  jmp end
  
