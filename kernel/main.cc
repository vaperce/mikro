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
#include <task_manager.hh>
#include <scheduler.hh>

extern "C" void toto(void)
{
  dsp::kout << "toto\n\n";
}

extern "C" void k_main(unsigned long magic, multiboot_info_t*	info)
{
  if (magic != MULTIBOOT_BOOTLOADER_MAGIC)
  {
    /* Something went wrong during boot, abort */
    err::panic("Incorrect multiboot magic.");
  }
  
  serial::manager->init(serial::COM_1);
#ifdef CONSOLE_SERIAL
  dsp::dwriter = serial::manager;
#endif
  dsp::kout << "mikro is booting...\n\n";

  mem::manager->init();
  irq::manager->init();
  task::manager->init();

  info = 0;

  task::Task *task = task::manager->build((u32)&toto, 0);
  scheduler::scheduler->addTask(task);

  while (1)
    ;
}
