/*
 * File: init.cc
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: Init functions for x86
 *
 */

#include <serial_manager.hh>
#include <display_manager.hh>
#include <memory_manager.hh>
#include <irq_manager.hh>
#include <smp_manager.hh>
#include <cpu_info.hh>
#include <cpu_features.hh>
#include <task_manager.hh>
#include <paging.hh>
#include <errors.hh>
#include <logger.hh>
#include <arch/acpi.hh>
#include <gdbstub.hh>
#include <syscall.hh>

#include <init.hh>

int initBsp(multiboot_info_t* info)
{
#ifdef CONSOLE_SERIAL
  serial::manager->init(serial::COM_1);
  dsp::dwriter = serial::manager;
#endif

  cpu::info.init();
  mem::manager.init();
  irq::manager.init();
  syscallInit();

#ifdef GDBSTUB
  debug::gdbStub.init();
#endif

  if (!mem::initPaging(info))
  {
    log::fatal("Paging") << "Initialization failed.";
    panic();
  }

  if (acpi::manager.init())
  {
    smp::manager.init();
    acpi::manager.release();
  }
  else
  {
    log::warn("SMP") << "Unable to find infos about CPU(s)";
  }

  cpu::features.init();
  task::manager->init();

  return 1;
}

int initAp()
{
  mem::manager.initAp();

  return 1;
}
