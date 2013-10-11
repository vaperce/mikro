/**
 * \file mhandle.hh
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief Channel message handle for IPC
 */

#ifndef MHANDLE_HH_
#define MHANDLE_HH_

#include "ipc/connection.hh"

namespace ipc
{

  class Mhandle
  {
    public:
      Mhandle()
        : _online(false)
      { }

      bool reply(Connection &conn)
      {
        if (!_online)
          return false;

        _online = false;
        conn = _connection;
        return true;
      }

      void online(const Connection &connection)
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

      Connection &connection()
      {
        return _connection;
      }

    private:
      bool _online;
      Connection _connection;
  };

}

#endif /* !MHANDLE_HH_ */
