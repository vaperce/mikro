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
        : _sender(sender), _userPayload(payload), _userPayloadSize(payloadSize)
      { }

      task::Thread *sender()
      {
        return _sender;
      }

      void *userPayload()
      {
        return _userPayload;
      }

      size_t userPayloadSize()
      {
        return _userPayloadSize;
      }

    private:
      task::Thread *_sender;
      void *_userPayload;
      size_t _userPayloadSize;
  };

}

#endif /* !MESSAGE_HH_ */
