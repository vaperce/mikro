/*
 * File: main.cc
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: First C++ code executed
 *
 */

#include <compiler_tools.hh>
#include <multiboot.h>
#include <multiboot_info.hh>
#include <errors.hh>
#include <smp_manager.hh>
#include <logger.hh>
#include <test_manager.hh>
#include <scheduler.hh>
#include <init.hh>
#include <init_daemon.hh>

extern "C" asmcall void k_main(unsigned long magic, multiboot_info_t*	info)
{
  if (magic != MULTIBOOT_BOOTLOADER_MAGIC)
  {
    /* Something went wrong during boot, abort */
    log::fatal("PANIC") << "Incorrect multiboot magic.";
    panic();
  }

  log::info("Mikro") << "Kernel is booting...";

  initBsp(info);

  log::info("Mikro") << "Launch daemons...";

// FIXME: Panic
#if 0
  for (auto &daemon : task::initDaemons)
  {
    mem::AddressSpace* as = mem::newAD();
    void* entry = daemon.load(as);
    task::Task* task = task::manager->build(as, (size_t)entry, 3);
    scheduler::scheduler->addTask(task);
  }

#endif

  //test::manager->run();

  while (1)
    ;
}
