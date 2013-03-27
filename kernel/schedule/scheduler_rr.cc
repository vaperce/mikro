#include <scheduler_rr.hh>

#if 0
namespace scheduler
{
  RoundRobinScheduler scheduler_rr;
  Scheduler *scheduler = &scheduler_rr;

  RoundRobinScheduler::RoundRobinScheduler()
    : _tasks(new List<task::Task*>()), _cur_task(0)
  {
  }

  void RoundRobinScheduler::addTask(task::Task *task)
  {
    _tasks->push_back(task);
  }

  void RoundRobinScheduler::schedule()
  {
    task::Task *task_to;
    task::Task *task_from;

    task::manager->updateCurrentTime(_cur_task);

    if (_tasks->empty())
      return;
    if (_tasks->size() == 1 && _cur_task != 0)
      return;

    /* FIXME: if curTask->run_time > 100 : do switch */

    task_to = _tasks->pop_front();

    task_from = _cur_task;
    _cur_task = task_to;

    /* FIXME: if not task_from->finish: */
    if (task_from != 0)
      _tasks->push_back(task_from);

    task::manager->switchTo(task_from, task_to);
    // Code not recheable!
  }
}
#endif
