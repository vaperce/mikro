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
  _msgLock.lock();
  if (_msgInQueue.empty())
  {
    _msgLock.unlock();
    return 0;
  }

  Message *res = _msgInQueue.pop_front();
  _msgLock.unlock();

  return res;
}

int Chandle::putMessage(Message *msg)
{
  _msgLock.lock();
  if (!_msgInQueue.push_back(msg))
  {
    _msgLock.unlock();
    return -ENOMEM;
  }

  _msgLock.unlock();
  return 0;
}

int Chandle::putMessageBack(Message *msg)
{
  _msgLock.lock();
  if (!_msgInQueue.push_front(msg))
  {
    _msgLock.unlock();
    return -ENOMEM;
  }

  _msgLock.unlock();
  return 0;
}

}
