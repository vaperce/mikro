/*
 * File: syscall_mem.cc
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: Memory Related syscalls
 *
 */

#include <scheduler.hh>
#include <syscall.hh>
#include <cpu.hh>

__asmcall void* sys_mmap(void* vaddr, const size_t nrPages, u16 flags)
{
  task::Task* task = cpu::myself->current_task;

  assert(task != 0);
  return task->getAS()->mmap(vaddr, nrPages, flags);
}

__asmcall int sys_munmap(void* vaddr)
{
  task::Task* task = cpu::myself->current_task;

  assert(task != 0);
  return task->getAS()->munmap(vaddr);
}

__asmcall int sys_map_change_rights(void* vaddr, u16 flags)
{
  task::Task* task = cpu::myself->current_task;

  assert(task != 0);
  return task->getAS()->changeRights(vaddr, flags);
}
