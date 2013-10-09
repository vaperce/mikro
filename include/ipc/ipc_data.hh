/**
 * \file ipc_data.hh
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief IPC Data Management
 */

#ifndef IPC_DATA_HH_
#define IPC_DATA_HH_

#include "ref_count.hh"

class IpcData
  : public RefCount
{
  public:
    IpcData(size_t data = 0)
      : _data(data)
    { }

    size_t getData()
    {
      return _data;
    }

    void setData(size_t d)
    {
      _data = d;
    }

  private:
    size_t _data;
};

#endif /* !IPC_DATA_HH_ */
