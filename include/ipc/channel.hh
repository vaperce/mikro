/**
 * \file channel.hh
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief IPC channel management
 */

#ifndef CHANNEL_HH_
#define CHANNEL_HH_

#include "ipc/mhandle.hh"
#include "map.hh"
#include "spinlock.hh"

#define CHANNEL_NAME_MAX 254

namespace ipc
{

  class Channel
  {
    public:
      enum Type
      {
        ONE_TO_ONE,
        ONE_TO_N
      };

      Channel(char *name, task::Thread *owner, Type type)
        : _name(name), _type(type), _owner(owner), _mhandles(0),
          _mhandleSize(0)
      { }

      ~Channel()
      {
        delete _name;
        delete [] _mhandles;
      }

      bool init(size_t nrMhandles);

      char *getName()
      {
        return _name;
      }

      Type getType()
      {
        return _type;
      }

      task::Thread *getOwner()
      {
        return _owner;
      }

      int addConnection(task::Thread *thread);
      int removeConnection(pid_t pid);

      int setMhandle(Chandle *connection);
      Chandle *replyMhandle(int mid)
      {
        if (mid >= _mhandleSize)
          return 0;

        return _mhandles[mid].reply();
      }

    private:
      char *_name;
      Type _type;

      task::Thread *_owner;
      Map<pid_t, task::Thread *> _connected;
      Spinlock _conLock;

      Mhandle *_mhandles;
      int _mhandleSize;
  };

}

#endif /* !CHANNEL_HH_ */
