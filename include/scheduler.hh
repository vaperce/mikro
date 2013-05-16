#ifndef SCHEDULER_HH_
# define SCHEDULER_HH_

# include <map.hh>
# include <scheduler_rr.hh>
# include <spinlock.hh>
# include <task_manager.hh>

namespace scheduler
{
  class Scheduler
  {
    public:
      Scheduler()
        : _lastPID(0)
      { }

      bool add(task::Task *task);
      void remove(task::Task *task);
      /*
       * FIXME: This is the generic function, check ALLOW_RECEIVE before using
       */
      bool changeStatus(task::Task *task, u32 status);

      task::Task *getTask(size_t pid)
      {
        Map<size_t, task::Task *>::Iterator it = _tasks.find(pid);
        if (it == _tasks.end())
          return 0;

        return (*it).second;
      }

      inline void directSchedule(task::Task *task)
      {
        _algo.directSchedule(task);
      }

      inline void schedule()
      {
        _algo.schedule();
      }

      inline __noreturn void idle()
      {
        _algo.idle();
      }

    private:
      SchedulerImpl<SCHEDULER> _algo;
      Map<size_t, task::Task *> _tasks;
      Spinlock _slTasks;
      size_t _lastPID;

      bool getNewPID(size_t &newPID)
      {
        /*
         * TODO: fix the following issues
         *  - PID starvation
         *  - PID randomization
         */
        newPID = ++_lastPID;
        return true;
      }
  };

  extern Scheduler scheduler;
}

#endif /* SCHEDULER_HH_ */
