/**
 * \file ipc.cc
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief IPC Manager
 */

#include "cpu.hh"
#include "ipc/ipc.hh"
#include "scheduler.hh"
#include "thread.hh"

#define DEFAULT_NR_MHANDLES 12

namespace ipc
{

Map<char *, Channel*> IPCThreadManager::_channels;
Spinlock IPCThreadManager::_channelLock;

int IPCThreadManager::createChannel(char *name, Channel::Type type)
{
  int errCode;
  size_t cid;
  Channel *channel = new Channel(name, type);
  Chandle *chandle;

  if (!channel)
    return -ENOMEM;

  Pair<Map<char *, Channel*>::Iterator, bool> res_insert =
    _channels.insert(make_pair(name, channel));

  if (res_insert.first == _channels.end())
  {
    errCode = -ENOMEM;
    goto error_1;
  }

  if (!res_insert.second)
  {
    errCode = -ECHAN;
    goto error_1;
  }

  chandle = getFreeChandle(cid);

  if (!chandle)
  {
    errCode = -ECHAND;
    goto error_1;
  }

  if (!channel->init(Connection(chandle, cpu::myself->current_thread),
        DEFAULT_NR_MHANDLES)) // FIXME
  {
    errCode = -ENOMEM;
    goto error_2;
  }

  if (type == Channel::ONE_TO_ONE)
    chandle->online(Chandle::ONE_TO_ONE, channel);
  else
    chandle->online(Chandle::ONE_TO_N_SERVER, channel);

  return cid;

error_2:
    _channels.erase(res_insert.first);
error_1:
  delete channel;
  return errCode;
}

int IPCThreadManager::openChannel(char *name)
{
  int res;
  size_t cid;
  Map<char *, Channel*>::Iterator it_chan = _channels.find(name);

  if (it_chan == _channels.end())
    return -ECHAN;

  Channel *channel = (*it_chan).second;
  Chandle *chandle = getFreeChandle(cid);

  if (!chandle)
    return -ECHAND;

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

  return cid;
}

int IPCThreadManager::closeChannel(size_t cid)
{
  Chandle *chandle = getChandle(cid);
  if (!chandle)
    return -ECHAND;

  if (!chandle->isOnline())
    return -ECHAND;

  Channel *channel = chandle->channel();
  chandle->offline();

  Map<char *, Channel*>::Iterator it_chan = _channels.find(channel->getName());
  assert(it_chan != _channels.end());

  _channels.erase(it_chan);
  return 0;
}

int IPCThreadManager::send(size_t cid, Message *msg)
{
  Chandle *chandle = getChandle(cid);

  if (!chandle)
    return -ECHAND;

  if (!chandle->isOnline())
    return -ECHAND;

  if (chandle->mode() == Chandle::ONE_TO_N_SERVER)
    return -ECHAND;

  Connection conn;
  if (!chandle->getConnection(conn))
    return -ECHAN;

  return doSend(msg, conn);
}

int IPCThreadManager::send(size_t cid, pid_t pid, Message *msg)
{
  Chandle *chandle = getChandle(cid);

  if (!chandle)
    return -ECHAND;

  if (!chandle->isOnline())
    return -ECHAND;

  if (chandle->mode() != Chandle::ONE_TO_N_SERVER)
    return -ECHAND;

  Channel *channel = chandle->channel();
  Connection conn;

  if (!channel->getConnection(pid, conn))
    return -ECHAN;

  return doSend(msg, conn);
}

int IPCThreadManager::send(size_t cid, Message *msg, size_t mid)
{
  Chandle *chandle = getChandle(cid);

  if (!chandle)
    return -ECHAND;

  if (!chandle->isOnline())
    return -ECHAND;

  if (chandle->mode() != Chandle::ONE_TO_N_SERVER)
    return -ECHAND;

  Channel *channel = chandle->channel();
  Connection conn;

  if (!channel->replyMhandle(mid, conn))
    return -EMHAND;

  return doSend(msg, conn);
}

int IPCThreadManager::receive(size_t cid, void *recvData, size_t recvSize)
{
  Chandle *chandle = getChandle(cid);

  if (!chandle)
    return -ECHAND;

  if (!chandle->isOnline())
    return -ECHAND;

  return doReceive(chandle, recvData, recvSize);
}

#if 0
int IPCThreadManager::srcv(size_t cid, Message *msg, void *recvData,
    size_t recvSize, task::Thread *thread)
{
  
}
#endif

int IPCThreadManager::doSend(Message *mesg, Connection &conn)
{
  switch (conn.chandle()->putMessage(mesg))
  {
    case 1:
      break;

    case 0:
      scheduler::scheduler.remove(cpu::myself->current_thread);
      scheduler::scheduler.schedule();

    case -ENOMEM:
      return -ENOMEM;

    default:
      panic();
  }

  Action &action = conn.thread()->ipcManager._action;
  int err = action.doCopyFromSender(mesg, conn.thread());

  switch (err)
  {
    case 0:
      conn.thread()->setReturn(mesg->payloadSize());
      scheduler::scheduler.directSchedule(conn.thread());

    case -EMSIZE:
    case -EFAULT:
      break;

    default:
      panic();
  }

  conn.thread()->setReturn(err);
  scheduler::scheduler.add(conn.thread());
  return err;
}

int IPCThreadManager::doReceive(Chandle *chandle, void *recvData,
    size_t recvSize)
{
  _action.setReceiving(recvData, recvSize);
  Message *mesg = chandle->getMessage();

  if (!mesg)
  {
    scheduler::scheduler.remove(cpu::myself->current_thread);
    scheduler::scheduler.schedule();
  }
  else
  {
    int err = _action.doCopyFromRcver(mesg);

    switch (err)
    {
      case 0:
        mesg->sender()->setReturn(0);
        err = mesg->payloadSize();
        break;

      case -EMSIZE:
      case -EFAULT:
        mesg->sender()->setReturn(err);
        break;

      default:
        panic();
    }

    scheduler::scheduler.add(mesg->sender());
    return err;
  }
}

}
