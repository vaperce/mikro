#include <multiboot.h>
#include <multiboot_info.hh>

#include <console.hh>
#include <gdt_manager.hh>

GDTManager gdtm;

extern "C" void k_main(unsigned long magic, multiboot_info_t*	info)
{
  if (magic != MULTIBOOT_BOOTLOADER_MAGIC)
  {
    /* Something went wrong during boot, abort */
    mko::kout << "Fatal error during boot, abort ...";
  }
  else
  {
    gdtm.initDefaultGDT();

    mko::kout << "mikro is booting...\n\n";
    dumpMultibootInfo(info);
  }

  while (1)
    ;
}
