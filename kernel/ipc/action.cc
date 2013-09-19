/**
 * \file action.cc
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief IPC actions
 */

#include "ipc/action.hh"
#include "scheduler.hh"
#include "thread.hh"

namespace ipc
{

bool Action::setReceiving(int cid, void *data, size_t size)
{
  if (_cid != 0)
    return false;

  _data = data;
  _size = size;
  _cid = cid;

  return true;
}

int Action::doCopy(Message *mesg, task::Thread *thread, bool sender)
{
  if (_size < mesg->payloadSize())
    return -ENOCHAN; // FIXME

  if (sender)
    return doCopyFromSender(mesg, thread);

  return doCopyFromRcver(mesg);
}

int Action::doCopyFromSender(Message *mesg, task::Thread *rcver)
{
  void *vaddr = mem::kernelAD.mmapIPC(rcver->getAS(), _data, false,
      mesg->payload());

  if (!vaddr)
    return -EFAULT;

  memcpy(vaddr, mesg->payload(), mesg->payloadSize());
  mem::kernelAD.munmapIPC();

  return 0;
}

int Action::doCopyFromRcver(Message *mesg)
{
  void *vaddr = mem::kernelAD.mmapIPC(mesg->sender()->getAS(), mesg->payload(),
      true, _data);

  if (!vaddr)
    return -EFAULT;

  memcpy(_data, vaddr, mesg->payloadSize());
  mem::kernelAD.munmapIPC();

  return 0;
}

}
