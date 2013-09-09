/**
 * \file ipc.cc
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief IPC Manager
 */

#if 0
#include "ipc/ipc.hh"
#include "syscall.hh"

namespace ipc
{

Map<char *, Channel *> IPCManager::_channels;
Spinlock IPCManager::_channelLock;

int IPCManager::createChannel(char *name, Channel::Type type, size_t &cid)
{
  Pair<Map<char *, Channel *>::Iterator, bool> res_insert =
    _channel.insert(make_pair(name, Channel(name, 
}

}
#endif
