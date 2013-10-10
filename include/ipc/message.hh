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
        : _sender(sender), _payload(payload),
          _mesgSize(payloadSize),
          _data(0)
      { }

      task::Thread *sender()
      {
        return _sender;
      }

      void *payload()
      {
        return _payload;
      }

      size_t mesgSize()
      {
        return _mesgSize;
      }

      void setClient(size_t mhandleId, IpcData *data, bool del = false);
      void write(void *to, void *payload);

    private:
      task::Thread *_sender;
      void *_payload;
      size_t _mesgSize;

      size_t _mhandleId;
      IpcData *_data;
  };

}

#endif /* !MESSAGE_HH_ */
