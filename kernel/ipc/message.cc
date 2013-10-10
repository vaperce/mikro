/**
 * \file message.cc
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief IPC Message abstraction
 */

#include "cstring.hh"
#include "ipc/message.hh"

#define MESG_PID_BIT (1 << (sizeof(size_t) * 8 - 1))
#define MESG_DEL_BIT (1 << (sizeof(size_t) * 8 - 2))

namespace ipc
{

void Message::setClient(size_t mhandleId, IpcData *data, bool del)
{
  if (del)
    _mhandleId = mhandleId | MESG_DEL_BIT;
  else
    _mhandleId = mhandleId;

  _data = data;
  _mesgSize += 2 * sizeof(size_t);
}

void Message::write(void *to, void *payload)
{
  size_t *userData = (size_t *) to;
  size_t payloadSize = _mesgSize;

  /* Write client meta data if needed */
  if (_data)
  {
    /* Write Mhandle id + flags */
    if (_data->isPID())
      *userData = _mhandleId | MESG_PID_BIT;
    else
      *userData = _mhandleId;
    userData++;

    /* Write private data */
    *userData = _data->getData();
    userData++;

    payloadSize -= 2 * sizeof(size_t);
  }

  /* Write Payload */
  memcpy((void *) userData, payload, payloadSize);
}

}
