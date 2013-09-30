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
#include <options.hh>
#include <compat_checker.hh>

char *k_cmd;

extern "C" __asmcall void k_main(unsigned long magic,
    multiboot_info_t* info)
{
  if (magic != MULTIBOOT_BOOTLOADER_MAGIC)
    earlyAbort("Incorrect Multiboot bootloader magic");
  compat_checker.check();

  // Console init - Use screen by default
  dsp::kout.init();

  log::info("Mikro") << "Commande line: " << (info->cmdline ? (char*)info->cmdline : "");
  log::info("Mikro") << "Kernel is booting...";

  initBsp(info);

  log::info("Mikro") << "Launch daemons...";

  u32 i = 1;
  for (auto &daemon : task::initDaemons)
  {
    mem::AddressSpace* as = mem::newAD();
    void* entry = daemon.load(as);
    task::Task* task = new task::Task(as, (size_t) entry);
    if (!task || !task->init())
    {
      log::fatal("Daemon") << "Cannot init daemon task #" << i;
      panic();
    }

    scheduler::scheduler.add(task);
    i++;
  }
  task::initDaemons.clear();

  test::TestManager().run();

  scheduler::scheduler.init();
}
