/**
 * \file chandle.hh
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief Channel handle for IPC
 */

#ifndef CHANDLE_HH_
#define CHANDLE_HH_

#include "ipc/channel.hh"
#include "ipc/message.hh"
#include "list.hh"
#include "spinlock.hh"

namespace ipc
{

  class Chandle
  {
    public:
      enum Mode
      {
        OFFLINE,
        ONE_TO_ONE,
        ONE_TO_N_SERVER,
        ONE_TO_N_CLIENT
      };

      Chandle()
        : _mode(OFFLINE)
      { }

      void offline()
      {
        _lock.lock();
        _mdode = OFFLINE;
        clearMessQueue();
        _lock.unlock();
      }

      void online(Mode mode, Channel *channel, Chandle *connection,
          void *recvData, size_t recvSize);

      Mode mode()
      {
        Mode tmpMode;
        _lock.lock();
        tmpMode =  _mode;
        _lock.unlock();

        return tmpMode;
      }

      size_t getPrivateData()
      {
        size_t tmpData;
        _lock.lock();
        tmpData =  _privateData;
        _lock.unlock();

        return tmpData;
      }

      void setPrivateData(size_t pData)
      {
        _lock.lock();
        _privateData = pData;
        _lock.unlock();
      }

    private:
      Channel *_channel;
      Chandle *_connection;
      Mode _mode;

      size_t _privateData;

      void *_userRecvData;
      size_t _userRecvSize;

      List<Message> _messInQueue;

      Spinlock _lock;

      void clearMessQueue();
  };

}

#endif /* !CHANDLE_HH_ */
