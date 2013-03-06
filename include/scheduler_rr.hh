#ifndef SCHEDULER_RR_HH_
# define SCHEDULER_RR_HH_

/*
 * Scheduler Round Robin
 */

# include <scheduler.hh>

namespace scheduler
{
  class RoundRobinScheduler : public Scheduler
  {
    public:
      virtual void addTask(task::Task *task);
      virtual void schedule();
  };
}

#endif /* SCHEDULER_RR_HH_ */
