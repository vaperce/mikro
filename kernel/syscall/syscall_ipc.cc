/**
 * \file syscall_ipc.cc
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief Generic system calls for inter process communication
 */

#include "cpu.hh"
#include "scheduler.hh"
#include "syscall.hh"

__asmcall int sys_receive(void* vaddr, size_t size)
{
  task::Task* task = cpu::myself->current_task;

  if (task->status == task::RUNNING)
  {
    scheduler::scheduler.remove(task);

    // TODO: handle page fault if error on send
    if ((size_t) vaddr >= KERNEL_AS_BEGIN)
      return -1;
    task->receive_vaddr = vaddr;
    task->receive_size = size;

    task->status |= task::ALLOW_RECEIVE;
  }

  return 0;
}
