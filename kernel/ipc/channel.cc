/**
 * \file channel.cc
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief IPC channel management
 */

#include "ipc/channel.hh"
#include "thread.hh"

namespace ipc
{

bool Channel::init(size_t nrMhandles)
{
  if (_mhandles || !nrMhandles)
    return false;

  _mhandles = new Mhandle[nrMhandles];

  if (!_mhandles)
    return false;

  _mhandleSize = nrMhandles;
  return true;
}

int Channel::addConnection(task::Thread *thread)
{
  _conLock.lock();
  Pair<Map<pid_t, task::Thread*>::Iterator, bool> insert_res =
    _connected.insert(make_pair(thread->getPid(), thread));

  if (insert_res.first == _connected.end())
  {
    _conLock.unlock();
    return -ENOMEM;
  }

  _conLock.unlock();
  return !insert_res.second;
}

int Channel::removeConnection(pid_t pid)
{
  _conLock.lock();
  Map<pid_t, task::Thread*>::Iterator el = _connected.find(pid);

  if (el == _connected.end())
  {
    _conLock.unlock();
    return -ENOCHAN;
  }

  _connected.erase(el);
  _conLock.unlock();

  return 0;
}

int Channel::setMhandle(Chandle *connection)
{
  int id = -1;

  for (int i = 0; i < _mhandleSize; i++)
    if (!_mhandles[i].isOnline())
    {
      id = i;
      break;
    }

  if (id == -1)
    return -1;

  _mhandles[id].online(connection);

  return id;
}

}
