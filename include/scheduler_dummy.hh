#ifndef SCHEDULER_RR_HH_
# define SCHEDULER_RR_HH_

/*
 * Dummy Scheduler
 */

# include <task_manager.hh>
# include <scheduler_common.hh>
# include <types.hh>
# include <list_embedded.hh>
# include <spinlock.hh>
# include <compiler_tools.hh>

namespace scheduler
{

  template<>
  class SchedulerImpl<Dummy>
  {
    public:
      SchedulerImpl<Dummy>();
      bool addTask(task::Task *task);
      bool removeTask(task::Task *task);
      void initSchedule();
      void directSchedule(irq::RegsDump *curDump, task::Task *task);
      void schedule(irq::RegsDump *curDump);

    private:
      ListEmbedded<task::Task> _tasks;
      Spinlock          _sltasks;
  };
}

#endif /* SCHEDULER_RR_HH_ */
