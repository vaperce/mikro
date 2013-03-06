#ifndef SCHEDULER_HH_
# define SCHEDULER_HH_

# include <task_manager.hh>

namespace scheduler
{
  
  class Scheduler
  {
    public:
      virtual void addTask(task::Task *task) = 0;
      virtual void schedule() = 0;
  };

  extern Scheduler *scheduler;
}

#endif /* SCHEDULER_HH_ */
