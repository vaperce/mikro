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
#include <serial_manager.hh>
#include <irq_manager.hh>
#include <panic.hh>
#include <smp_manager.hh>
#include <logger.hh>
#include <task_manager.hh>
#include <scheduler.hh>

extern "C" void k_main(unsigned long magic, multiboot_info_t*	info)
{
  if (magic != MULTIBOOT_BOOTLOADER_MAGIC)
  {
    /* Something went wrong during boot, abort */
    err::panic("Incorrect multiboot magic.");
  }
  
  log::info("Mikro") << "Kernel is booting...";

  serial::manager->init(serial::COM_1);
#ifdef CONSOLE_SERIAL
  dsp::dwriter = serial::manager;
#endif

  mem::manager->init();
  irq::manager->init();
  task::manager->init();

  info = 0;

  log::info("test") << dsp::hex << 0x2A;

  while (1)
    ;
}
