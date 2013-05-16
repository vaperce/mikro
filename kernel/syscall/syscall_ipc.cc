/**
 * \file syscall_ipc.cc
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief Generic system calls for inter process communication
 */

#include "cpu.hh"
#include "paging.hh"
#include "scheduler.hh"
#include "syscall.hh"

/*
 * TODO:
 *  - add standard error codes
 *  - SMP issues
 */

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

    // TODO: handle more than one page size
    if (size > 0x1000)
      return -1;

    task->receive_size = size;

    task->status |= task::ALLOW_RECEIVE;
  }

  return 0;
}

__asmcall int sys_send(size_t pid, void* vaddr, size_t size)
{
  task::Task* task = scheduler::scheduler.getTask(pid);
  if (!task)
    return -1;

  if (task->status != task::ALLOW_RECEIVE)
    return -1;

  if (task->receive_size < size)
    return -1;

  void *copyPtr = mem::kernelAD.mmap(0, *task->as, task->receive_vaddr, 0,
      mem::READ | mem::WRITE);

  if (!copyPtr)
    return -1;

  memcpy(copyPtr, vaddr, size);
  // TODO: set properly syscall return

  scheduler::scheduler.directSchedule(task);

  return 0;
}
