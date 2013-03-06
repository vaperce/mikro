#include <scheduler_rr.hh>

namespace scheduler
{
  RoundRobinScheduler scheduler_rr;
  Scheduler *scheduler = &scheduler_rr;

  RoundRobinScheduler::RoundRobinScheduler()
    : _tasks(new List<task::Task*>())
  {
  }

  void RoundRobinScheduler::addTask(task::Task *task)
  {
    _tasks->push_back(task);
  }

  void RoundRobinScheduler::schedule()
  {
    task::Task *task_to;

    task::manager->updateCurrentTime();

    if (_tasks->empty())
      return;

    /* FIXME: if curTask->run_time > 100 : do switch */

    task_to = _tasks->pop_front();
    _tasks->push_back(task_to);
    task::manager->switchTo(task_to);
    // Code not recheable!
  }
}
