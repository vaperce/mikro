/**
 * \file channel.hh
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief IPC channel management
 */

#ifndef CHANNEL_HH_
#define CHANNEL_HH_

#define CHANNEL_NAME_MAX 254

#include "map.hh"
#include "thread.hh"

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

      bool init(size_t nrMhandles)
      {
        if (_mhandles || !nrMhandles)
          return false;

        _mhandles = new Mhandle[nrMhandles];

        if (!_mhandles)
          return false;

        _mhandleSize = nrMhandles;
        return true;
      }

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
      int removeConnection(task::Thread *thread)
      {
        return removeConnection(thread->getPid());
      }

      Mhandle *getMhandle(size_t id)
      {
        if (id >= _mhandleSize)
          return 0;
        return _mhandles[id];
      }

      bool setMhandle(size_t id, Mhandle *mh)
      {
        if (id >= _mhandleSize)
          return false;

        _mhandles[id] = mh;
        return true;
      }

      bool clearMhandle(size_t id)
      {
        if (id >= _mhandleSize)
          return false;

        _mhandles[id] = 0;
        return true;
      }

    private:
      char *_name;
      Type _type;

      task::Thread *_owner;
      Map<pid_t, task::Thread *> _connected;

      Mhandle *_mhandles;
      size_t _mhandleSize;
  };

}

#endif /* !CHANNEL_HH_ */
