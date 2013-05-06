#include <scheduler_rr.hh>

namespace scheduler
{
  SchedulerImpl<RoundRobin>::SchedulerImpl()
    : _cur_task(0)
  {
  }

  __attribute__((noreturn)) void SchedulerImpl<RoundRobin>::idle()
  {
    while (1)
      asmf::hlt();
  }

  void SchedulerImpl<RoundRobin>::addTask(task::Task *task)
  {
    _sltasks.lock();
    _tasks.push_back(task);
    _sltasks.unlock();
  }

  void SchedulerImpl<RoundRobin>::schedule()
  {
    task::Task* task_to;
    task::Task* task_from = _cur_task;

    task::manager.updateCurrentTime(_cur_task);

    if (_tasks.empty())
      return;
    if (_tasks.size() == 1 && _cur_task != 0)
      return;

    /* Locked section */
    _sltasks.lock();
    task_to = _tasks.pop_front();

    if (task_from != 0)
      _tasks.push_back(task_from);
    _sltasks.unlock();
    /* End Locked section */

    _cur_task = task_to;

    task::manager.switchTo(task_from, task_to);
    // Code not recheable!
  }
}
