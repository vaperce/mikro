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
#include <arch/percpu.hh>
#include <cpu_info.hh>
#include <cpu.hh>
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
  mem::manager.arch.initEarly();
  irq::manager.init();
  syscall::manager.init();

#ifdef GDBSTUB
  debug::gdbStub.init();
#endif

  mem::initPaging(info);
  mem::manager.init();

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
  task::manager.init();
  log::info("CPU") << dsp::hex << cpu::myself;
  log::info("CPU") << dsp::hex << cpu::myself->id;


  return 1;
}

int initAp(u32 id)
{
  cpu::info.init();
  irq::manager.initAp();
  mem::manager.init();
  smp::initCpuVar();
  cpu::features.init();
  task::manager.init();

  cpu::myself = new cpu::CPU(id);
  log::info("CPU") << dsp::hex << cpu::myself;
  log::info("CPU") << dsp::hex << cpu::myself->id;

  return 1;
}
