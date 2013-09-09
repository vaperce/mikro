#ifndef SCHEDULER_HH_
# define SCHEDULER_HH_

# include <map.hh>
# include <scheduler_dummy.hh>
# include <spinlock.hh>
# include <task_manager.hh>

namespace scheduler
{
  class Scheduler
  {
    public:
      void init()
      {
        _algo.initSchedule();
      }

      void add(task::Thread *thread)
      {
        _algo.addThread(thread);
      }

      void remove(task::Thread *thread)
      {
        _algo.removeThread(thread);
      }

      /* WARNING: call this function ONLY from syscall */
      void directSchedule(task::Thread *thread)
      {
        _algo.directSchedule(irq::manager.getCurrentRegsDump(), thread);
      }

      /* WARNING: call this function from other Interrupts */
      void directSchedule(irq::RegsDump *curDump, task::Thread *thread)
      {
        _algo.directSchedule(curDump, thread);
      }

      /* WARNING: call this function ONLY from syscall */
      void schedule()
      {
        _algo.schedule(irq::manager.getCurrentRegsDump());
      }

      /* WARNING: call this function from other Interrupts */
      void schedule(irq::RegsDump *curDump)
      {
        _algo.schedule(curDump);
      }

    private:
      SchedulerImpl<SCHEDULER> _algo;
  };

  extern Scheduler scheduler;
}

#endif /* SCHEDULER_HH_ */
