OUTPUT_FORMAT("elf64-x86-64")
ENTRY(k_entry)

SECTIONS
{
	. = 0x100000 + SIZEOF_HEADERS;
	KERNEL_VMA = .;

	.text ALIGN (0x1000): AT(ADDR(.text) - KERNEL_VMA)
	{
		*(.multiboot) 
    *(.text)
    *(.gnu.linkonce.t*)
	}

	.rodata ALIGN (0x1000) : AT(ADDR(.rodata) - KERNEL_VMA)
	{
    start_ctors = .;
    *(SORT(.ctors*))
    end_ctors = .;

    start_dtors = .;
    *(SORT(.dtors*))
    end_dtors = .;

		*(.rodata*)
    *(.gnu.linkonce.r*)
	}

	.data ALIGN (0x1000): AT(ADDR(.data) - KERNEL_VMA)
	{
		*(.data)
    *(.gnu.linkonce.d*)
	}

  .bss : AT(ADDR(.bss) - KERNEL_VMA)
  { 
    .sbss = .;
    *(COMMON)
    *(.bss) 
    *(.gnu.linkonce.b*)
    .ebss = .;
  }

  /DISCARD/ :
  {
    *(.comment)
    *(.eh_frame) 
  }
}
