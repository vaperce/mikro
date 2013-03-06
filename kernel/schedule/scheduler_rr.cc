#include <scheduler_rr.hh>

namespace scheduler
{
  RoundRobinScheduler scheduler_rr;
  Scheduler *scheduler = &scheduler_rr;

  void RoundRobinScheduler::addTask(task::Task *task)
  {
    (void)task;
  }

  void RoundRobinScheduler::schedule()
  {

  }
}
