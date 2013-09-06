/**
 * \file channel.cc
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief IPC channel management
 */

#include "ipc/channel.hh"

namespace ipc
{

int Channel::addConnection(task::Task *task)
{
  Pair<Map<pid_t, task::Task*>::Iterator, bool> insert_res =
    _connected.insert(make_pair(task->getPid(), task));

  if (insert_res.first == _connected.end())
    return -1;

  return !insert_res.second;
}

int Channel::removeConnection(pid_t pid)
{
  Map<pid_t, task::Task*>::Iterator el = _connected.find(pid);

  if (el == _connected.end())
    return 1;

  _connected.erase(el);
  return 0;
}

}
