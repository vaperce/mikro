/**
 * \file action.hh
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief IPC Actions
 */

#ifndef ACTION_HH_
#define ACTION_HH_

#include "arch/asm.hh"
#include "ipc/message.hh"

namespace ipc
{

  class Action
  {
    public:
      Action()
        : _cid(0)
      {}

      bool setReceiving(int cid, void *data, size_t size);
      int doCopy(Message *mesg, task::Thread *thread, bool sender);
      bool checkCanCopy(int cid)
      {
        return !asmf::Atomic<ARCH_GENERIC>::cas32(cid, 0, (u32 *) &_cid);
      }

    private:
      void *_data;
      size_t _size;
      volatile int _cid;

      int doCopyFromSender(Message *mesg, task::Thread *rcver);
      int doCopyFromRcver(Message *mesg);
  };

}

#endif /* !ACTION_HH_ */
