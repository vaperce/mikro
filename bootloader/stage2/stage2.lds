SECTIONS
{
	. = 0x1000;

	.entry : 
  { 
    *(.entry) 
  }

	.text : 
  { 
    *(.text) 
  }
}
