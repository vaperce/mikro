OUTPUT_FORMAT("elf32-i386")
OUTPUT_ARCH("i386")
ENTRY(k_entry)

SECTIONS
{
  . = 0xC0010000 + SIZEOF_HEADERS;

  .text ALIGN (0x1000):
  {
    _stext = .;
    *(.multiboot)
      *(.text)
      *(.text.*)
      *(.gnu.linkonce.t*)
    _etext = .;
  }

  .rodata ALIGN (0x1000) :
  {
    _srodata = .;
    *(.multiboot)
    start_ctors = .;
    *(SORT(.ctors*))
      end_ctors = .;

    start_dtors = .;
    *(SORT(.dtors*))
      end_dtors = .;

    *(.rodata*)
      *(.gnu.linkonce.r*)
    _erodata = .;
  }

  .data ALIGN (0x1000):
  {
    _sdata = .;
    *(.data)
      *(.gnu.linkonce.d*)
  }

  .bss :
  {
    _sbss = .;
    .sbss = .;
    *(COMMON)
      *(.bss)
      *(.gnu.linkonce.b*)
    .ebss = .;
    _ebss = .;
  }

  .pagetables ALIGN(0x1000) (NOLOAD) :
  {
    _bootpdt = .;
    . = . + 0x1000;
    _bootpt = .;
    _bootpt_entry = . | 0x7;
    . = . + 0x1000;
    _extrapt = .;
    . = . + 0x1000;
  }

  .kstack ALIGN(0x1000) (NOLOAD) :
  {
    . = . + 0x1000;
    _bootstack = .;
  }

  .cpuvar ALIGN(0x1000) :
  {
    _scpuvar = .;
    *(.cpuvar)
    _ecpuvar = .;
  }

  /DISCARD/ :
  {
    *(.comment)
      *(.eh_frame)
  }
}
