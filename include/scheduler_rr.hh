#ifndef SCHEDULER_RR_HH_
# define SCHEDULER_RR_HH_

/*
 * Round Robin Scheduler
 */

# include <task_manager.hh>
# include <scheduler_common.hh>
# include <types.hh>
# include <list.hh>
# include <spinlock.hh>
# include <compiler_tools.hh>

namespace scheduler
{

  template<>
  class SchedulerImpl<RoundRobin>
  {
    public:
      SchedulerImpl<RoundRobin>();
      void addTask(task::Task *task);
      void schedule();
      __noreturn void idle();

      inline task::Task* getCurrent()
      {
        return _cur_task;
      }

    private:
      List<task::Task*> _tasks;
      Spinlock          _sltasks;
      task::Task        *_cur_task;
  };
}

#endif /* SCHEDULER_RR_HH_ */
