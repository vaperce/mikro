OUTPUT_FORMAT("elf32-i386")
OUTPUT_ARCH("i386")
ENTRY(k_entry)

SECTIONS
{
	. = 0xC0010000 + SIZEOF_HEADERS;

	.text ALIGN (0x1000):
	{
		*(.multiboot) 
    *(.text)
    *(.gnu.linkonce.t*)
	}

	.rodata ALIGN (0x1000) :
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

	.data ALIGN (0x1000):
	{
		*(.data)
    *(.gnu.linkonce.d*)
	}

  .bss :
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
