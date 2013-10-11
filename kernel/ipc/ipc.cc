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

Map<char *, Channel*, LessString> IPCThreadManager::_channels;
Spinlock IPCThreadManager::_channelLock;

int IPCThreadManager::createChannel(char *name, Channel::Type type)
{
  int errCode;
  size_t cid;
  Channel *channel = new Channel(name, type);
  Chandle *chandle;

  if (!channel)
    return -ENOMEM;

  _channelLock.lock();
  Pair<Map<char *, Channel*>::Iterator, bool> res_insert =
    _channels.insert(make_pair(name, channel));
  _channelLock.unlock();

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
    chandle->online(Chandle::ONE_TO_ONE, channel, 0);
  else
    chandle->online(Chandle::ONE_TO_N_SERVER, channel, 0);

  return cid;

error_2:
  _channelLock.lock();
  _channels.erase(res_insert.first);
  _channelLock.unlock();
error_1:
  delete channel;
  return errCode;
}

int IPCThreadManager::openChannel(char *name)
{
  int res;
  size_t cid;
  IpcData *data;

  _channelLock.lock();
  Map<char *, Channel*>::Iterator it_chan = _channels.find(name);

  if (it_chan == _channels.end())
  {
    _channelLock.unlock();
    return -ECHAN;
  }

  Channel *channel = (*it_chan).second;
  Chandle *chandle = getFreeChandle(cid);

  if (!chandle)
  {
    _channelLock.unlock();
    return -ECHAND;
  }

  Connection myConn(chandle, cpu::myself->current_thread);

  if (channel->getType() != Channel::ONE_TO_ONE)
  {
    task::Process *serverProcess = channel->getOwner().thread()->getProcess();
    data = serverProcess->ipcManager.getPrivate(serverProcess->getPid());

    if (!data)
    {
      _channelLock.unlock();
      return -ENOMEM;
    }
  }

  res = channel->addConnection(myConn);

  if (res < 0)
  {
    _channelLock.unlock();
    return res;
  }

  chandle->setConnection(channel->getOwner());
  if (channel->getType() == Channel::ONE_TO_ONE)
  {
    chandle->online(Chandle::ONE_TO_ONE, channel, 0);
    channel->getOwner().chandle()->setConnection(myConn);
  }
  else
    chandle->online(Chandle::ONE_TO_N_CLIENT, channel, data);

  _channelLock.unlock();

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

  _channelLock.lock();

  Map<char *, Channel*>::Iterator it_chan = _channels.find(channel->getName());
  assert(it_chan != _channels.end());
  delete (*it_chan).second;
  _channels.erase(it_chan);

  _channelLock.unlock();

  return 0;
}

int IPCThreadManager::send(size_t cid, Message *msg)
{
  Chandle *chandle = getChandle(cid);

  if (!chandle || !chandle->isOnline() ||
      chandle->mode() == Chandle::ONE_TO_N_SERVER)
  {
    delete msg;
    return -ECHAND;
  }

  Connection conn;
  if (!chandle->getConnection(conn))
  {
    delete msg;
    return -ECHAN;
  }

  return doSend(msg, conn);
}

int IPCThreadManager::send(size_t cid, pid_t pid, Message *msg)
{
  Chandle *chandle = getChandle(cid);

  if (!chandle || !chandle->isOnline() ||
      chandle->mode() != Chandle::ONE_TO_N_SERVER)
  {
    delete msg;
    return -ECHAND;
  }

  Channel *channel = chandle->channel();
  Connection conn;

  if (!channel->getConnection(pid, conn))
  {
    delete msg;
    return -ECHAN;
  }

  return doSend(msg, conn);
}

int IPCThreadManager::send(size_t cid, Message *msg, size_t mid)
{
  Chandle *chandle = getChandle(cid);

  if (!chandle || !chandle->isOnline() ||
      chandle->mode() != Chandle::ONE_TO_N_SERVER)
  {
    delete msg;
    return -ECHAND;
  }

  Channel *channel = chandle->channel();
  Connection conn;

  if (!channel->replyMhandle(mid, conn))
  {
    delete msg;
    return -EMHAND;
  }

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

int IPCThreadManager::srcv(size_t cid, Message *msg, void *recvData,
    size_t recvSize)
{
  Chandle *chandle = getChandle(cid);

  if (!chandle || !chandle->isOnline() ||
      chandle->mode() == Chandle::ONE_TO_N_SERVER)
  {
    delete msg;
    return -ECHAND;
  }

  Connection conn;
  if (!chandle->getConnection(conn))
  {
    delete msg;
    return -ECHAN;
  }

  switch (conn.chandle()->putMessage(msg))
  {
    case 1:
      break;

    case 0:
      return doReceive(chandle, recvData, recvSize);

    case -ENOMEM:
    {
      delete msg;
      return -ENOMEM;
    }

    default:
      panic();
  }

  Action &action = conn.thread()->ipcManager._action;
  int err = action.doCopyFromSender(msg, conn.thread());

  switch (err)
  {
    case 0:
      _action.setReceiving(recvData, recvSize);
      scheduler::scheduler.remove();
      chandle->setReceiving();
      conn.thread()->setReturn(msg->payloadSize());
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

int IPCThreadManager::setPrivate(size_t cid, size_t mid, size_t data)
{
  Chandle *chandle = getChandle(cid);

  if (!chandle || !chandle->isOnline() ||
      chandle->mode() == Chandle::ONE_TO_N_SERVER)
    return -ECHAND;

  Channel *channel = chandle->channel();
  Connection conn;

  if (!channel->getMhandleConn(mid, conn))
    return -EMHAND;

  IpcData *ipcData = conn.chandle()->getData();
  assert(ipcData);
  ipcData->setData(data, false);

  return 0;
}

int IPCThreadManager::doSend(Message *msg, Connection &conn)
{
  switch (conn.chandle()->putMessage(msg))
  {
    case 1:
      break;

    case 0:
      scheduler::scheduler.remove();
      scheduler::scheduler.schedule();

    case -ENOMEM:
      delete msg;
      return -ENOMEM;

    default:
      panic();
  }

  Action &action = conn.thread()->ipcManager._action;
  int err = action.doCopyFromSender(msg, conn.thread());

  switch (err)
  {
    case 0:
      conn.thread()->setReturn(msg->payloadSize());
      scheduler::scheduler.directSchedule(conn.thread());

    case -EMSIZE:
    case -EFAULT:
      break;

    default:
      panic();
  }

  delete msg;
  conn.thread()->setReturn(err);
  scheduler::scheduler.add(conn.thread());
  return err;
}

int IPCThreadManager::doReceive(Chandle *chandle, void *recvData,
    size_t recvSize)
{
  _action.setReceiving(recvData, recvSize);

  cpu::myself->current_thread->unsetStatus(task::RUNNING);
  cpu::myself->current_thread->save(irq::manager.getCurrentRegsDump());

  Message *msg = chandle->getMessage();

  if (!msg)
  {
    cpu::myself->current_thread = 0;
    scheduler::scheduler.schedule();
  }
  else
  {
    int err = _action.doCopyFromRcver(msg);

    switch (err)
    {
      case 0:
        msg->sender()->setReturn(0);
        err = msg->payloadSize();
        break;

      case -EMSIZE:
      case -EFAULT:
        msg->sender()->setReturn(err);
        break;

      default:
        panic();
    }

    cpu::myself->current_thread->setStatus(task::RUNNING);
    scheduler::scheduler.add(msg->sender());
    delete msg;

    return err;
  }
}

IpcData *IPCProcessManager::getPrivate(pid_t pid_server)
{
  IpcData *res;
  Map<pid_t, IpcData>::Iterator it_data;

  _dataLock.lock();
  it_data = _privateData.find(pid_server);

  if (it_data == _privateData.end())
  {
    pid_t pid = cpu::myself->current_thread->getPid();
    Pair<Map<pid_t, IpcData>::Iterator, bool> res_insert =
      _privateData.insert(make_pair(pid_server, IpcData(pid)));

    if (res_insert.first == _privateData.end())
    {
      _dataLock.unlock();
      return 0;
    }

    res = &((*res_insert.first).second);
  }
  else
    res = &((*it_data).second);

  res->up();
  _dataLock.unlock();
  return res;
}

void IPCProcessManager::clearPrivate(pid_t pid_server)
{
  Map<pid_t, IpcData>::Iterator it_data;

  _dataLock.lock();
  it_data = _privateData.find(pid_server);

  assert(it_data != _privateData.end());
  _privateData.erase(it_data);

  _dataLock.unlock();
}

}
