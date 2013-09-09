/**
 * \file channel.cc
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief IPC channel management
 */

#if 0
#include "ipc/channel.hh"

namespace ipc
{

int Channel::addConnection(task::Thread *thread)
{
  Pair<Map<pid_t, task::Thread*>::Iterator, bool> insert_res =
    _connected.insert(make_pair(thread->getPid(), thread));

  if (insert_res.first == _connected.end())
    return -ENOMEM;

  return !insert_res.second;
}

int Channel::removeConnection(pid_t pid)
{
  Map<pid_t, task::Thread*>::Iterator el = _connected.find(pid);

  if (el == _connected.end())
    return -ENOCHAN;

  _connected.erase(el);
  return 0;
}

}
#endif
