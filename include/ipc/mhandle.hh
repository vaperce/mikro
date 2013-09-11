/**
 * \file mhandle.hh
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief Channel message handle for IPC
 */

#ifndef MHANDLE_HH_
#define MHANDLE_HH_

#include "ipc/chandle.hh"

namespace ipc
{

  class Mhandle
  {
    public:
      Mhandle()
        : _online(false)
      { }

      Chandle *reply()
      {
        if (!_online)
          return 0;

        _online = false;
        return _connection;
      }

      void online(Chandle *connection)
      {
        _online = true;
        _connection = connection;
      }

      void offline()
      {
        _online = false;
      }

      bool isOnline()
      {
        return _online;
      }

    private:
      bool _online;
      Chandle *_connection;
  };

}

#endif /* !MHANDLE_HH_ */
