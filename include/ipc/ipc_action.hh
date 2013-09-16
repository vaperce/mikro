/**
 * \file ipc_action.hh
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief IPC Actions
 */

#ifndef IPC_ACTION_HH_
#define IPC_ACTION_HH_

#include "ipc/message.hh"

namespace ipc
{

  class IPCAction
  {
    public:
      IPCAction()
        : _cid(0)
      {}

      enum Situation
      {
        SENDER,
        RECEIVER,
        NONE
      };

      enum SendError
      {
        OK              = 0,
        NOT_LISTENED    = -1,
        NOT_ENOUGH_ROOM = -2,
        EFAULT_SENDER   = -3,
        EFAULT_RCVER    = -4
      };

      bool receive(int cid, void *data, size_t size);
      SendError send(int cid, Message *mesg, task::Thread *thread,
          Situation situation);

    private:
      void *_data;
      size_t _size;
      volatile int _cid;

      SendError doIPCCopyFromSender(Message *mesg, task::Thread *rcver);
      SendError doIPCCopyFromRcver(Message *mesg);
      SendError doIPCCopy(Message *mesg, task::Thread *rcver);
  };

}

#endif /* !IPC_ACTION_HH_ */
