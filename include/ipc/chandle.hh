/**
 * \file chandle.hh
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief Channel handle for IPC
 */

#ifndef CHANDLE_HH_
#define CHANDLE_HH_

#include "ipc/message.hh"
#include "list.hh"
#include "spinlock.hh"

namespace ipc
{

  class Channel;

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
        _mode = OFFLINE;
        // TODO: clearMessQueue();
      }

      void online(Mode mode, Channel *channel, Chandle *connection)
      {
        _mode = mode;
        _channel = channel;
        _connection = connection;
      }

      Mode mode()
      {
        return _mode;
      }

      Message *getMessage();
      bool putMessage(Message *mess);

    private:
      Channel *_channel;
      Chandle *_connection;
      Mode _mode;

      void clearMessQueue();
      List<Message *> _messInQueue;
      Spinlock _messLock;
  };

}

#endif /* !CHANDLE_HH_ */
