/**
 * \file task.cc
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief Generic task implementation
 */

#include "scheduler.hh"
#include "task.hh"

namespace task
{

size_t Task::_lastPid = 1;

bool Task::kSend(void *data, size_t size, irq::RegsDump *curDump)
{
  if (!unsetAndCheckStatus(task::ALLOW_RECEIVE))
  {
    /* The task is not in receive mode */
    _kSendLock.lock();
    _kSendStack.push_front(Mess(data, size));
    _kSendLock.unlock();
  }
  else
  {
    /* The task is in receive mode */
    if (_receiveSize < size + sizeof(size_t))
    {
      log::err("Kernel IPC") << "FAILED user land has not provide enough memory";
      return true;
    }

    if (!doIPCCopy(data, size, 0))
      return false;

    setStatus(task::RUNNING);
    _arch.setReturn(size);
    scheduler::scheduler.directSchedule(curDump, this);
  }

  return true;
}

bool Task::kReceive(Mess *mess, size_t receiveSize)
{
  _kSendLock.lock();
  if (_kSendStack.empty())
  {
    _kSendLock.unlock();
    return false;
  }

  if (_kSendStack.back().size + sizeof(size_t) > receiveSize)
  {
    _kSendLock.unlock();
    log::err("Kernel IPC") << "FAILED user land has not provide enough memory";
    return false;
  }

  *mess = _kSendStack.pop_back();
  _kSendLock.unlock();

  return true;
}

/* WARNING: do not check if size is OK */
bool Task::doIPCCopy(void *data, size_t size, size_t senderPID)
{
  size_t *copyPtr = (size_t *) mem::kernelAD.mmap(0, *_as, _receiveVaddr, 1,
      mem::READ | mem::WRITE);

  if (!copyPtr)
    return false;

  // TODO: handle page fault
  *copyPtr = senderPID;
  memcpy((void *) (++copyPtr), data, size);

  mem::kernelAD.munmap((void *) copyPtr);
  return true;
}

}
