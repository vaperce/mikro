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

  task->setReceive(vaddr, size);
  task::Task::Mess mess;
  if (task->kReceive(&mess, size))
  {
    /* Kernel has a message to send */
    if (!task->doIPCCopy(mess.data, mess.size, 0))
      return -1;

    task->setStatus(task::RUNNING);
    return mess.size;
  }
  else
  {
    /* Kernel has no message to send */
    task->setStatus(task::UNSCHEDULE_ME);

    scheduler::scheduler.schedule();
    task->setStatus(task::ALLOW_RECEIVE);
    return cpu::myself->current_task->getReturn();
  }
}

int sys_send(size_t pid, void* vaddr, size_t size)
{
  task::Task* taskReceive = scheduler::scheduler.getTask(pid);
  task::Task* taskSend = cpu::myself->current_task;
  if (!taskReceive || taskReceive == taskSend)
    return -1;

  // TODO: handle more than one page size
  if (taskReceive->getReceiveSize() < size + sizeof(size_t))
    return -1;

  if (!taskReceive->unsetAndCheckStatus(task::ALLOW_RECEIVE))
    return -1;

  if (!taskReceive->doIPCCopy(vaddr, size, taskSend->getPid()))
    return -1;

  taskReceive->setStatus(task::RUNNING);

  scheduler::scheduler.directSchedule(taskReceive);
  taskSend->setReturn(0);

  return size;
}
