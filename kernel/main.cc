/*
 * File: main.cc 
 * Author: Julien Freche <julien.freche@lse.epita.fr> 
 *
 * Description: First C++ code executed
 *
 */

#include <multiboot.h>
#include <multiboot_info.hh>
#include <display_manager.hh>
#include <memory_manager.hh>
#include <irq_manager.hh>

extern "C" void k_main(unsigned long magic, multiboot_info_t*	info)
{
  if (magic != MULTIBOOT_BOOTLOADER_MAGIC)
  {
    /* Something went wrong during boot, abort */
    dsp::kout << "Fatal error during boot, abort ...";
  }
  else
  {
    mem::manager->init();
    irq::manager->init();

    dsp::kout << "mikro is booting...\n\n";
    info = 0;
    //dumpMultibootInfo(info);
  }

  while (1)
    ;
}
