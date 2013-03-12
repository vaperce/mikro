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

  mem::manager->init();
  if (!mem::Paging::init(info))
    err::panic("Paging initialization failed.");
  irq::manager->init();
  task::manager->init();

  char *toto = (char *)  mem::Paging::kernelAD.mmap(0, 6,
      mem::Paging::ZONE_NORMAL | mem::Paging::READ | mem::Paging::WRITE);

  for (u32 i = 0; i < 6 * 0x1000; i += 6)
  {
    toto[i] = 'V';
    toto[i + 1] = 'i';
    toto[i + 2] = 'c';
    toto[i + 3] = 't';
    toto[i + 4] = 'o';
    toto[i + 5] = 'r';
  }

  toto = (char *)  mem::Paging::kernelAD.mmap(0, 12,
      mem::Paging::ZONE_NORMAL | mem::Paging::READ | mem::Paging::WRITE);

  for (u32 i = 0; i < 12 * 0x1000; i += 6)
  {
    toto[i] = 'V';
    toto[i + 1] = 'i';
    toto[i + 2] = 'c';
    toto[i + 3] = 't';
    toto[i + 4] = 'o';
    toto[i + 5] = 'r';
  }

  toto = (char *) mem::Paging::kernelAD.mmap(0, (void *) 0x7ffe000, 1,
      mem::Paging::READ | mem::Paging::WRITE);
  for (u32 i = 0; i < 0x1000 - 6; i += 6)
  {
    toto[i] = 'V';
    toto[i + 1] = 'i';
    toto[i + 2] = 'c';
    toto[i + 3] = 't';
    toto[i + 4] = 'o';
    toto[i + 5] = 'r';
  }


  log::info("Paging") << "it works!";

  test::manager->run();

  while (1)
    ;
}
