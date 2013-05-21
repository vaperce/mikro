#ifndef TASK_HH_
# define TASK_HH_

# include <arch/task_i.hh>
# include <list_embedded.hh>
# include <paging.hh>
# include <types.hh>

namespace task
{
  enum Status
  {
    ASLEEP = 0x0,
    RUNNING = 0x1,

    ALLOW_RECEIVE = 0x2,
    UNSCHEDULE_ME = 0x4
  };

  class Task
    : public ListEmbeddedItem<Task>
  {
    public:
      Task(mem::AddressSpace* as, size_t entry)
        : arch(as, entry), _as(as), _status(0), _receiveVaddr(0),
          _receiveSize(0)
      {}

      Task(size_t entry)
        : Task(mem::newAD(), entry)
      {}

      bool initPid()
      {
        return getNewPid(_pid);
      }

      size_t getPid()
      {
        return _pid;
      }

      mem::AddressSpace* getAS()
      {
        return _as;
      }

      bool getStatus(u32 val)
      {
        return (_status & val);
      }

      void setStatus(u32 val)
      {
        _status |= val;
      }

      void unsetStatus(u32 val)
      {
        _status &= ~val;
      }

      void setReceive(void *receiveVaddr, size_t receiveSize)
      {
        _receiveVaddr = receiveVaddr;
        _receiveSize = receiveSize;
      }

      void *getReceiveVaddr()
      {
        return _receiveVaddr;
      }

      size_t getReceiveSize()
      {
        return _receiveSize;
      }

      /* Time management */
      uint64_t run_start;
      uint32_t run_time;

      /* Arch dependant */
      TaskImpl<ARCH> arch;

    private:
      /* env */
      size_t _pid;
      mem::AddressSpace* _as;
      u32 _status;

      /* IPC */
      void *_receiveVaddr;
      size_t _receiveSize;

      static size_t _lastPid;

      static bool getNewPid(size_t &newPid)
      {
        /*
         * TODO: fix the following issues
         *  - PID starvation
         *  - PID randomization
         */
        newPid = ++_lastPid;
        return true;
      }
  };

}

#endif /* !TASK_HH_ */
