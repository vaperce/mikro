#include <cpu.hh>
#include <scheduler_rr.hh>

namespace scheduler
{
  SchedulerImpl<RoundRobin>::SchedulerImpl()
  {
  }

  __noreturn void SchedulerImpl<RoundRobin>::idle()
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

  void SchedulerImpl<RoundRobin>::removeTask(task::Task *task)
  {
    if (cpu::myself->current_task != task)
      return;

    _sltasks.lock();
    _tasks.erase(task);
    _sltasks.unlock();
  }

  void SchedulerImpl<RoundRobin>::directSchedule(task::Task *task)
  {
    task::Task* cur_task = cpu::myself->current_task;
    task::Task* task_to = task;
    task::Task* task_from = cur_task;

    task::manager.updateCurrentTime(cur_task);

    /* Locked section */
    _sltasks.lock();

    if (task_from != 0)
      _tasks.push_back(task_from);
    _sltasks.unlock();
    /* End Locked section */

    cpu::myself->current_task = task_to;

    task::manager.switchTo(task_from, task_to);
    // Code not recheable!
  }

  void SchedulerImpl<RoundRobin>::schedule()
  {
    task::Task* cur_task = cpu::myself->current_task;
    task::Task* task_to;
    task::Task* task_from = cur_task;

    task::manager.updateCurrentTime(cur_task);

    if (_tasks.empty())
      return;
    if (_tasks.size() == 1 && cur_task != 0)
      return;

    /* Locked section */
    _sltasks.lock();
    task_to = _tasks.pop_front();

    if (task_from != 0)
      _tasks.push_back(task_from);
    _sltasks.unlock();
    /* End Locked section */

    cpu::myself->current_task = task_to;

    task::manager.switchTo(task_from, task_to);
    // Code not recheable!
  }
}
