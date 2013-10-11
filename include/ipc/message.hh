/**
 * \file message.hh
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief IPC Message abstraction
 */

#ifndef MESSAGE_HH_
#define MESSAGE_HH_

#include "ipc/ipc_data.hh"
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
        : _sender(sender), _payload(payload), _payloadSize(payloadSize),
          _msgSize(payloadSize), _data(0)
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

      size_t msgSize()
      {
        return _msgSize;
      }

      void setClient(size_t mhandleId, IpcData *data, bool del = false);
      void write(void *to, void *payload);

    private:
      task::Thread *_sender;
      void *_payload;
      size_t _payloadSize;
      size_t _msgSize;

      size_t _mhandleId;
      IpcData *_data;
  };

}

#endif /* !MESSAGE_HH_ */
