/**
 * \file ipc_action.cc
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief IPC actions
 */

#include "arch/asm.hh"
#include "ipc/ipc_action.hh"
#include "scheduler.hh"
#include "thread.hh"

namespace ipc
{

bool IPCAction::receive(int cid, void *data, size_t size)
{
  if (_cid != 0)
    return false;

  _cid = cid;
  _data = data;
  _size = size;

  return true;
}

IPCAction::SendError IPCAction::send(int cid, Message *mesg,
    task::Thread *thread, Situation situation)
{
  int cas = asmf::Atomic<ARCH_GENERIC>::cas32(cid, 0, (u32 *) &_cid);

  if (!cas)
    return NOT_LISTENED;

  if (_size < mesg->payloadSize())
  {
    // TODO: handle this case
    return NOT_ENOUGH_ROOM;
  }

  switch (situation)
  {
    case SENDER:
      return doIPCCopyFromSender(mesg, thread);

    case RECEIVER:
      return doIPCCopyFromRcver(mesg);

    case NONE:
      return doIPCCopy(mesg, thread);
  }
}

IPCAction::SendError IPCAction::doIPCCopyFromSender(Message *mesg,
    task::Thread *rcver)
{
  void *vaddr = mem::kernelAD.mmapIPC(rcver->getAS(), _data, false);

  if (!vaddr)
    return EFAULT_RCVER;

  memcpy(vaddr, mesg->payload(), mesg->payloadSize());
  mem::kernelAD.munmapIPC(false);

  return OK;
}

IPCAction::SendError IPCAction::doIPCCopyFromRcver(Message *mesg)
{
  void *vaddr = mem::kernelAD.mmapIPC(mesg->sender()->getAS(),
      mesg->payload(), true);

  if (!vaddr)
    return EFAULT_SENDER;

  memcpy(_data, vaddr, mesg->payloadSize());
  mem::kernelAD.munmapIPC(true);

  return OK;
}

IPCAction::SendError IPCAction::doIPCCopy(Message *mesg, task::Thread *rcver)
{
  void *s_vaddr = mem::kernelAD.mmapIPC(mesg->sender()->getAS(),
      mesg->payload(), true);

  if (!s_vaddr)
    return EFAULT_SENDER;

  void *r_vaddr = mem::kernelAD.mmapIPC(rcver->getAS(), _data, false);

  if (!r_vaddr)
    return EFAULT_RCVER;

  memcpy(r_vaddr, s_vaddr, mesg->payloadSize());

  mem::kernelAD.munmapIPC(true);
  mem::kernelAD.munmapIPC(false);

  return OK;
}

}
