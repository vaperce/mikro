/**
 * \file message.hh
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief IPC Message abstraction
 */

#ifndef MESSAGE_HH_
#define MESSAGE_HH_

#include "types.hh"

namespace task
{
  class Thread;
}

namespace ipc
{

  class Message
  {
    public:
      Message(task::Thread *sender, void *payload, size_t payloadSize)
        : _sender(sender), _payload(payload), _payloadSize(payloadSize)
      { }

      task::Thread *sender()
      {
        return _sender;
      }

      void *payload()
      {
        return _payload;
      }

      size_t payloadSize()
      {
        return _payloadSize;
      }

      // TODO: add missing Metadata

    private:
      task::Thread *_sender;
      void *_payload;
      size_t _payloadSize;
  };

}

#endif /* !MESSAGE_HH_ */
