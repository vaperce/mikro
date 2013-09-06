/**
 * \file channel.hh
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief IPC channel management
 */

#ifndef CHANNEL_HH_
#define CHANNEL_HH_

#include "map.hh"
#include "task.hh"

namespace ipc
{

  struct Mhandle
  { };

  class Channel
  {
    public:
      enum Type
      {
        ONE_TO_ONE,
        ONE_TO_N
      };

      Channel(char *name, task::Task *owner, Type type, size_t nrMhandle)
        : _name(name), _type(type), _owner(owner), _mhandleSize(nrMhandle)
      {
        _mhandles = new Mhandle*[nrMhandle];
      }

      char *getName()
      {
        return _name;
      }

      Type getType()
      {
        return _type;
      }

      task::Task *getOwner()
      {
        return _owner;
      }

      int addConnection(task::Task *task);
      int removeConnection(pid_t pid);
      int removeConnection(task::Task *task)
      {
        return removeConnection(task->getPid());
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

      task::Task *_owner;
      Map<pid_t, task::Task *> _connected;

      Mhandle **_mhandles;
      size_t _mhandleSize;
  };

  Map<char *, Channel *> channels;
}

#endif /* !CHANNEL_HH_ */
