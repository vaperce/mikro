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
#include <panic.hh>
#include <smp_manager.hh>

extern "C" void k_main(unsigned long magic, multiboot_info_t*	info)
{
  if (magic != MULTIBOOT_BOOTLOADER_MAGIC)
  {
    /* Something went wrong during boot, abort */
    err::panic("Incorrect multiboot magic.");
  }
    
  dsp::kout << "mikro is booting...\n\n";

  mem::manager->init();
  irq::manager->init();

  info = 0;

  while (1)
    ;
}
