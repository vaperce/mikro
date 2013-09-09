/**
 * \file message.hh
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief IPC Message abstraction
 */

#ifndef MESSAGE_HH_
#define MESSAGE_HH_

#include "task.hh"

namespace ipc
{

  class Message
  {
    public:
      Message(task::Task *sender, void *payload, size_t payloadSize)
        : _sender(sender), _userPayload(payload), _userPayloadSize(payloadSize)
      { }

      bool check();

    private:
      task::Task *_sender;
      void *_userPayload;
      size_t _userPayloadSize;
  };

}

#endif /* !MESSAGE_HH_ */
