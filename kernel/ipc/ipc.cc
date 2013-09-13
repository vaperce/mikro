/**
 * \file ipc.cc
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief IPC Manager
 */

#include "cpu.hh"
#include "ipc/ipc.hh"
#include "thread.hh"

#define DEFAULT_NR_MHANDLES 12

namespace ipc
{

Map<char *, Channel*> IPCThreadManager::_channels;
Spinlock IPCThreadManager::_channelLock;

int IPCThreadManager::createChannel(char *name, Channel::Type type,
    size_t &cid)
{
  Channel *channel = new Channel(name, type);

  if (!channel)
    return -ENOMEM;

  Pair<Map<char *, Channel*>::Iterator, bool> res_insert =
    _channels.insert(make_pair(name, channel));

  if (res_insert.first == _channels.end())
    return -ENOMEM;

  if (!res_insert.second)
    return -ENOCHAN; // FIXME

  Chandle *chandle = getFreeChandle(cid);

  if (!chandle)
    return -ENOCHAN; // FIXME

  if (!channel->init(Connection(chandle, cpu::myself->current_thread),
        DEFAULT_NR_MHANDLES)) // FIXME
  {
    _channels.erase(res_insert.first);
    return -ENOMEM;
  }

  if (type == Channel::ONE_TO_ONE)
    chandle->online(Chandle::ONE_TO_ONE, channel);
  else
    chandle->online(Chandle::ONE_TO_N_SERVER, channel);

  return 0;
}

int IPCThreadManager::openChannel(char *name, size_t &cid)
{
  int res;
  Map<char *, Channel*>::Iterator it_chan = _channels.find(name);

  if (it_chan == _channels.end())
    return -ENOCHAN; // FIXME

  Channel *channel = (*it_chan).second;
  Chandle *chandle = getFreeChandle(cid);

  if (!chandle)
    return -ENOCHAN; // FIXME

  Connection myConn(chandle, cpu::myself->current_thread);
  res = channel->addConnection(myConn);

  if (res < 0)
    return res;

  chandle->setConnection(channel->getOwner());
  if (channel->getType() == Channel::ONE_TO_ONE)
  {
    chandle->online(Chandle::ONE_TO_ONE, channel);
    channel->getOwner().chandle()->setConnection(myConn);
  }
  else
    chandle->online(Chandle::ONE_TO_N_CLIENT, channel);

  return 0;
}

int IPCThreadManager::closeChannel(size_t cid)
{
  Chandle *chandle = getChandle(cid);
  if (!chandle)
    return -ENOCHAN; // FIXME

  if (!chandle->isOnline())
    return -ENOCHAN; // FIXME

  Channel *channel = chandle->channel();
  chandle->offline();

  Map<char *, Channel*>::Iterator it_chan = _channels.find(channel->getName());
  assert(it_chan != _channels.end());

  _channels.erase(it_chan);
  return 0;
}

int IPCThreadManager::send(size_t cid, Message *mess)
{
  Chandle *chandle = getChandle(cid);

  if (!chandle)
    return -ENOCHAN; // FIXME

  if (!chandle->isOnline())
    return -ENOCHAN; // FIXME

  if (chandle->mode() == Chandle::ONE_TO_N_SERVER)
    return -ENOCHAN; // FIXME

  Connection conn;
  if (!chandle->getConnection(conn))
    return -ENOCHAN; // FIXME

  return conn.chandle()->putMessage(mess, conn.thread());
}

int IPCThreadManager::send(size_t cid, pid_t pid, Message *mess)
{
  Chandle *chandle = getChandle(cid);

  if (!chandle)
    return -ENOCHAN; // FIXME

  if (!chandle->isOnline())
    return -ENOCHAN; // FIXME

  if (chandle->mode() != Chandle::ONE_TO_N_SERVER)
    return -ENOCHAN; // FIXME

  Channel *channel = chandle->channel();
  Connection conn;

  if (!channel->getConnection(pid, conn))
    return -ENOCHAN; // FIXME

  return conn.chandle()->putMessage(mess, conn.thread());
}

int IPCThreadManager::send(size_t cid, Message *mess, size_t mid)
{
  Chandle *chandle = getChandle(cid);

  if (!chandle)
    return -ENOCHAN; // FIXME

  if (!chandle->isOnline())
    return -ENOCHAN; // FIXME

  if (chandle->mode() != Chandle::ONE_TO_N_SERVER)
    return -ENOCHAN; // FIXME

  Channel *channel = chandle->channel();
  Connection conn;

  if (!channel->replyMhandle(mid, conn))
    return -ENOCHAN; // FIXME

  return conn.chandle()->putMessage(mess, conn.thread());
}
#if 0
int IPCThreadManager::receive(size_t cid, void *userMess, size_t *userMessSize)
{
   Chandle *chandle = getChandle(cid);

  if (!chandle)
    return -ENOCHAN; // FIXME

  if (!chandle->isOnline())
    return -ENOCHAN; // FIXME

  Message *mess = chandle->getMessage();

  if (!mess)
  {
    thread->setStatus(task::ALLOW_RECEIVE);

    // Yield
  }
  else
  {

  }
}
#endif
}
