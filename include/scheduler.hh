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

      bool add(task::Task *task);
      void remove(task::Task *task)
      {
        _algo.removeTask(task);
      }

      bool changeStatus(task::Task *task, u32 status)
      {
        switch (status)
        {
          case task::RUNNING:
            return _algo.addTask(task);

          case task::ASLEEP:
            return _algo.removeTask(task);

          default:
            return false;
        }

        return true;
      }

      task::Task *getTask(size_t pid)
      {
        Map<size_t, task::Task *>::Iterator it = _tasks.find(pid);
        if (it == _tasks.end())
          return 0;

        return (*it).second;
      }

      /* WARNING: call this function ONLY from syscall */
      void directSchedule(task::Task *task)
      {
        _algo.directSchedule(irq::manager.getCurrentRegsDump(), task);
      }

      /* WARNING: call this function from other Interrupts */
      void directSchedule(irq::RegsDump *curDump, task::Task *task)
      {
        _algo.directSchedule(curDump, task);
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
      Map<size_t, task::Task *> _tasks;
      Spinlock _slTasks;
  };

  extern Scheduler scheduler;
}

#endif /* SCHEDULER_HH_ */
