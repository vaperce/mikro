/**
 * \file ipc.hh
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief IPC Manager
 */

#ifndef IPC_MANAGER_HH_
#define IPC_MANAGER_HH_

#include "ipc/chandle.hh"
#include "ipc/channel.hh"
#include "ipc/mhandle.hh"
#include "spinlock.hh"

namespace ipc
{

  class IPCThreadManager
  {
    public:
      IPCThreadManager()
        : _chandles(0), _chandleSize(0)
      { }

      bool init(size_t nrChandles)
      {
        if (_chandles || !nrChandles)
          return false;

        _chandles = new Chandle[nrChandles];

        if (!_chandles)
          return false;

        _chandleSize = nrChandles;
        return true;
      }

      int createChannel(char *name, Channel::Type type, size_t &cid);
      int openChannel(char *name, size_t &cid);
      int closeChannel(size_t &cid);

      int send(size_t cid, Message &mess);
      int send(size_t cid, pid_t pid, Message &mess);
      int send(size_t cid, Message &mess, size_t mid);

      int receive(size_t cid, void *userMess, size_t *userMessSize);

      int clear();

    private:
      Chandle *_chandles;
      size_t _chandleSize;

      Chandle *getChandle(size_t id)
      {
        if (id-- >= _chandleSize || _chandles[id].mode() == Chandle::OFFLINE)
          return 0;

        return &_chandles[id];
      }

      Chandle *getFreeChandle(size_t &id)
      {
        for (id = 0; id < _chandleSize; id++)
          if (_chandles[id].mode() == Chandle::OFFLINE)
            return &_chandles[id++];

        return 0;
      }

      void *_userRecvData;
      size_t _userRecvSize;
      int _recvCid;

      static Map<char *, Channel *> _channels;
      static Spinlock _channelLock;
  };

  class IPCProcessManager
  {
    public:
      int change_private(size_t cid, size_t data);
      int get_private(size_t cid, size_t *data);

    private:
      Map<size_t, size_t> _privateData;
      Spinlock _dataLock;
  };

}

#endif /* !IPC_MANAGER_HH_ */
