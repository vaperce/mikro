/**
 * \file chandle.hh
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief Channel handle for IPC
 */

#ifndef CHANDLE_HH_
#define CHANDLE_HH_

#include "arch/asm.hh"
#include "ipc/connection.hh"
#include "ipc/message.hh"
#include "list.hh"
#include "spinlock.hh"

#define ONLINE_BIT  0
#define READY_BIT   1
#define DYING_BIT   2

namespace ipc
{

  class Channel;

  class Chandle
  {
    public:
      enum Mode
      {
        ONE_TO_ONE,
        ONE_TO_N_SERVER,
        ONE_TO_N_CLIENT
      };

      Chandle()
        : _flags(0)
      { }

      /* All the following functions MUST be used only by owner thread */
      void offline()
      {
        _flags = 0;
        _messLock.lock();
        _messInQueue.clear();
        _messLock.unlock();
      }

      void online(Mode mode, Channel *channel)
      {
        _mode = mode;
        _channel = channel;
        _connection.clear();
        asmf::Atomic<ARCH_GENERIC>::setBit(&_flags, ONLINE_BIT);
      }

      Channel *channel()
      {
        return _channel;
      }

      Mode mode()
      {
        return _mode;
      }

      Message *getMessage();

      /* All the following functions can be used by any thread */
      int putMessage(Message *mess, task::Thread *thread);
      void setDying()
      {
        asmf::Atomic<ARCH_GENERIC>::clearBit(&_flags, READY_BIT);
        asmf::Atomic<ARCH_GENERIC>::setBit(&_flags, DYING_BIT);
      }

      bool isOnline()
      {
        return _flags & (1 << ONLINE_BIT);
      }

      void setConnection(const Connection &connection)
      {
        _connection = connection;
        asmf::Atomic<ARCH_GENERIC>::setBit(&_flags, READY_BIT);
      }

      bool getConnection(Connection &conn)
      {
        if (_flags & (1 << READY_BIT))
        {
          conn = _connection;
          return true;
        }

        return false;
      }

    private:
      Channel *_channel;
      Connection _connection;
      Mode _mode;
      volatile u32 _flags;

      void clearMessQueue();
      List<Message *> _messInQueue;
      Spinlock _messLock;
  };

}

#endif /* !CHANDLE_HH_ */
