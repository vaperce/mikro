#ifndef SCHEDULER_HH_
# define SCHEDULER_HH_

# include <scheduler_rr.hh>
# include <task_manager.hh>

namespace scheduler
{

  class Scheduler
  {
    public:
      void addTask(task::Task *task)
      {
        algo.addTask(task);
      }

      inline void schedule()
      {
        algo.schedule();
      }

      inline __noreturn void idle()
      {
        algo.idle();
      }

    private:
      SchedulerImpl<SCHEDULER> algo;
  };

  extern Scheduler scheduler;
}

#endif /* SCHEDULER_HH_ */
