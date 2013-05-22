#ifndef TASK_HH_
# define TASK_HH_

# include <arch/asm.hh>
# include <arch/task_i.hh>
# include <list_embedded.hh>
# include <paging.hh>
# include <types.hh>

namespace task
{
  enum Status
  {
    ASLEEP = 8,
    RUNNING = 0,
    ALLOW_RECEIVE = 1,
    UNSCHEDULE_ME = 2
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

      /*
       * PID 0 is kernel!
       */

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

      bool getStatus(Status val)
      {
        return (_status & (1 << val));
      }

      void setStatus(Status val)
      {
        asmf::Atomic<ARCH_GENERIC>::setBit(&_status, val);
      }

      void unsetStatus(Status val)
      {
        asmf::Atomic<ARCH_GENERIC>::clearBit(&_status, val);
      }

      bool setAndCheckStatus(Status val)
      {
        return asmf::Atomic<ARCH_GENERIC>::testAndSetBit(&_status, val);
      }

      bool unsetAndCheckStatus(Status val)
      {
        return asmf::Atomic<ARCH_GENERIC>::testAndClearBit(&_status, val);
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

      struct Mess
      {
        Mess()
          : data(0), size(0)
        {}

        Mess(void *data, size_t size)
          : data(data), size(size)
        {}

        void *data;
        size_t size;
      };

      bool kSend(void *data, size_t size, irq::RegsDump *dump);
      bool kReceive(Mess *mess, size_t receiveSize);
      /* WARNING: do not check if size is OK */
      bool doIPCCopy(void *data, size_t size, size_t senderPID);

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

      List<Mess> _kSendStack;
      Spinlock _kSendLock;

      /* PID */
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
