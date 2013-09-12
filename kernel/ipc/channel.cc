/**
 * \file channel.cc
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief IPC channel management
 */

#include "ipc/channel.hh"
#include "thread.hh"

namespace ipc
{

bool Channel::init(const Connection &owner, size_t nrMhandles)
{
  if (_mhandles || !nrMhandles)
    return false;

  _mhandles = new Mhandle[nrMhandles];

  if (!_mhandles)
    return false;

  _mhandleSize = nrMhandles;
  _owner = owner;
  return true;
}

int Channel::addConnection(Connection &connection)
{
  _conLock.lock();
  Pair<Map<pid_t, Connection>::Iterator, bool> insert_res =
    _connections.insert(make_pair(connection.thread()->getPid(), connection));

  if (insert_res.first == _connections.end())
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
  Map<pid_t, Connection>::Iterator el = _connections.find(pid);

  if (el == _connections.end())
  {
    _conLock.unlock();
    return -ENOCHAN;
  }

  _connections.erase(el);
  _conLock.unlock();

  return 0;
}

int Channel::setMhandle(const Connection &connection)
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
