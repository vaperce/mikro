#ifndef SCHEDULER_RR_HH_
# define SCHEDULER_RR_HH_

/*
 * Scheduler Round Robin
 */

# include <scheduler.hh>
# include <types.hh>
# include <list.hh>

namespace scheduler
{
  class RoundRobinScheduler : public Scheduler
  {
    public:
      RoundRobinScheduler();
      virtual void addTask(task::Task *task);
      virtual void schedule();

    private:
      List<task::Task*> *_tasks;
      task::Task        *_cur_task;
  };
}

#endif /* SCHEDULER_RR_HH_ */
