/**
 * \file chandle.cc
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief Channel handle for IPC
 */

#include "ipc/chandle.hh"
#include "thread.hh"

namespace ipc
{

Message *Chandle::getMessage()
{
  _messLock.lock();
  if (_messInQueue.empty())
  {
    _messLock.unlock();
    return 0;
  }

  Message *res = _messInQueue.pop_front();
  _messLock.unlock();

  return res;
}

int Chandle::putMessage(Message *mess)
{
  _messLock.lock();
  if (!_messInQueue.push_back(mess))
  {
    _messLock.unlock();
    return -ENOMEM;
  }

  _messLock.unlock();
  return 0;
}

int Chandle::putMessageBack(Message *mess)
{
  _messLock.lock();
  if (!_messInQueue.push_front(mess))
  {
    _messLock.unlock();
    return -ENOMEM;
  }

  _messLock.unlock();
  return 0;
}

}
