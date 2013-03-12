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
#include <paging.hh>
#include <logger.hh>
#include <task_manager.hh>
#include <test_manager.hh>
#include <scheduler.hh>
#include <cpu_info.hh>

extern "C" void k_main(unsigned long magic, multiboot_info_t*	info)
{
  if (magic != MULTIBOOT_BOOTLOADER_MAGIC)
  {
    /* Something went wrong during boot, abort */
    err::panic("Incorrect multiboot magic.");
  }

  log::info("Mikro") << "Kernel is booting...";

#ifdef CONSOLE_SERIAL
  serial::manager->init(serial::COM_1);
  dsp::dwriter = serial::manager;
#endif

  cpu::info->init();
  cpu::info->printInfos();
  mem::manager->init();
  irq::manager->init();
  if (!mem::Paging::init(info))
    err::panic("Paging initialization failed.");
  task::manager->init();
  smp::manager->init();

  test::manager->run();

  while (1)
    ;
}
