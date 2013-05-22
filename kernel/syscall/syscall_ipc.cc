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
 * TODO: add standard error codes
 */

int sys_receive(void* vaddr, size_t size)
{
  task::Task* task = cpu::myself->current_task;

  if ((size_t) vaddr >= KERNEL_AS_BEGIN)
    return -1;
  if (size > 0x1000)
    return -1;

  if (!task->unsetAndCheckStatus(task::RUNNING))
    return -1;

  task::Task::Mess mess;
  if (task->kReceive(&mess, size))
  {
    /* Kernel has a message to send */
    void *copyPtr = mem::kernelAD.mmap(0, *task->getAS(), vaddr, 1,
        mem::READ | mem::WRITE);

    if (!copyPtr)
      return -1;

    memcpy(copyPtr, mess.data, mess.size);
    mem::kernelAD.munmap(copyPtr);

    task->setStatus(task::RUNNING);
    return mess.size;
  }
  else
  {
    /* Kernel has no message to send */
    task->setReceive(vaddr, size);
    task->setStatus(task::UNSCHEDULE_ME);

    scheduler::scheduler.schedule();
    task->setStatus(task::ALLOW_RECEIVE);
    return cpu::myself->current_task->arch.getReturn();
  }
}

int sys_send(size_t pid, void* vaddr, size_t size)
{
  task::Task* task = scheduler::scheduler.getTask(pid);
  if (!task || task == cpu::myself->current_task)
    return -1;

  // TODO: handle more than one page size
  if (task->getReceiveSize() < size)
    return -1;

  if (!task->unsetAndCheckStatus(task::ALLOW_RECEIVE))
    return -1;

  void *copyPtr = mem::kernelAD.mmap(0, *task->getAS(),
      task->getReceiveVaddr(), 1, mem::READ | mem::WRITE);

  if (!copyPtr)
    return -1;

  // TODO: handle page fault
  memcpy(copyPtr, vaddr, size);
  mem::kernelAD.munmap(copyPtr);
  cpu::myself->current_task->arch.setReturn(0);

  task->setStatus(task::RUNNING);
  scheduler::scheduler.directSchedule(task, irq::manager.getCurrentRegsDump());
  return size;
}
