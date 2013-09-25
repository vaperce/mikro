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

  return doSend(cid, mess, conn);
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

  return doSend(cid, mess, conn);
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

  return doSend(cid, mess, conn);
}

int IPCThreadManager::receive(size_t cid, void *userMess,
    size_t userMessSize, task::Thread *thread)
{
  Chandle *chandle = getChandle(cid);

  if (!chandle)
    return -ENOCHAN; // FIXME

  if (!chandle->isOnline())
    return -ENOCHAN; // FIXME

  Message *mesg_q = chandle->getMessage();

  if (!mesg_q)
  {
    // TODO: check if synchronisation is OK here
    scheduler::scheduler.remove(cpu::myself->current_thread);
    assert(_action.setReceiving(cid, userMess, userMessSize));
    scheduler::scheduler.schedule();
    return 0;
  }
  else
  {
    int err = _action.doCopy(mesg_q, thread, false);

    switch (err)
    {
      case 0:
        mesg_q->sender()->setReturn(0);
        err = mesg_q->payloadSize();

      case -ENOCHAN: // FIXME: size problem bad error code
        mesg_q->sender()->setReturn(-ENOCHAN);

        if (!(err = chandle->putMessageBack(mesg_q)))
          err = -ENOCHAN; // FIXME

      case -EFAULT:
        mesg_q->sender()->setReturn(-EFAULT);

        if (!(err = chandle->putMessageBack(mesg_q)))
          err = -ENOCHAN; // FIXME

      default:
        panic();
    }

    scheduler::scheduler.add(mesg_q->sender());
    return err;
  }
}

int IPCThreadManager::doSend(int cid, Message *mesg, Connection &conn)
{
  Action &action = conn.thread()->ipcManager._action;

  if (!action.checkCanCopy(cid))
    return conn.chandle()->putMessage(mesg);

  int err = action.doCopy(mesg, conn.thread(), true);

  switch (err)
  {
    case 0:
      conn.thread()->setReturn(mesg->payloadSize());
      scheduler::scheduler.directSchedule(conn.thread());
      return 0;

    case -ENOCHAN: // FIXME: size problem bad error code
      conn.thread()->setReturn(-ENOCHAN);
      scheduler::scheduler.add(conn.thread());

      if ((err = conn.chandle()->putMessage(mesg)))
        return err;

      return -ENOCHAN; // FIXME

    case -EFAULT:
      conn.thread()->setReturn(-EFAULT);
      scheduler::scheduler.add(conn.thread());

      if ((err = conn.chandle()->putMessage(mesg)))
        return err;

      return -ENOCHAN; // FIXME

    default:
      panic();
  }
}

}
