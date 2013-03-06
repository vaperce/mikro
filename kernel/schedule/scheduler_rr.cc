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

    if (_tasks->empty())
      return;
   
    task_to = _tasks->pop_front();
    task::manager->switchTo(task_to);
    _tasks->push_back(task_to);
  }
}
