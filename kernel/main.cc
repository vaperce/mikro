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

  char *toto = (char *) mem::kernelAD.mmap(0, 6, mem::READ | mem::WRITE);
  for (u32 i = 0; i < 0x6000; i++)
    toto[i] = 'V';

  mem::kernelAD.munmap((void *) toto);

  test::manager->run();

  while (1)
    ;
}
