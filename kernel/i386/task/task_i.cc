/**
 * \file task_i.cc
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief Task implementation for i386
 */

#include "arch/asm.hh"
#include "arch/gdt_manager.hh"
#include "arch/task_i.hh"
#include "cstring.hh"
#include "logger.hh"
#include "memory_manager.hh"

namespace task
{

TaskImpl<i386>::TaskImpl(mem::AddressSpace *as, uint32_t entry)
{
  /* Set general registers to 0 */
  regs.edi = 0;
  regs.esi = 0;
  regs.ebp = 0;

  regs.ebx = 0;
  regs.edx = 0;
  regs.ecx = 0;
  regs.eax = 0;

  /* Set selector */
  regs.cs = USER_CODE_SEL;
  regs.ds = USER_DATA_SEL;
  regs.fs = USER_DATA_SEL;
  regs.ss = USER_DATA_SEL;
  regs.es = USER_DATA_SEL;
  regs.gs = USER_DATA_SEL;

  /* Set eflags */
  regs.eflags = (1 << 1) | (1 << 9);

  // TODO: remove this from here
  esp0 = (u32) mem::kernelAD.mmap(0, 2, mem::READ | mem::WRITE);
  esp0 += 4096 * 2 - 100;

  /* Set stack and entry point */
  regs.esp_prev = (u32) as->mmap(0, 2, mem::READ | mem::WRITE);
  regs.esp_prev += 4096 * 2 - 100;
  regs.eip = entry;
}

}
