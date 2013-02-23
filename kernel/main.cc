#include <multiboot.h>

#include <console.hh>
#include <gdt_manager.hh>

GDTManager gdtm;

extern "C" void k_main(unsigned long magic, multiboot_info_t*	info)
{
  if (magic != 0x2BADB002)
  {
    /* Something went wrong during boot, abort */
    mko::kout << "Fatal error during boot, abort ...";
  }
  else
  {
    gdtm.initDefaultGDT();

    mko::kout << "mikro is booting...\n\n" 
              << "Magic multiboot = " << mko::hex << magic << "\n"
              << "Info Struct addr = " << info << mko::dec;
  }

  while (1)
    ;
}
