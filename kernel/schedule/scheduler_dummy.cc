#include <cpu.hh>
#include <scheduler_dummy.hh>

namespace scheduler
{
  SchedulerImpl<Dummy>::SchedulerImpl()
  {
  }

  bool SchedulerImpl<Dummy>::addTask(task::Task *task)
  {
    _sltasks.lock();
    if (task->getStatus(task::RUNNING))
    {
      _sltasks.unlock();
      return false;
    }
    task->setStatus(task::RUNNING);

    _tasks.push_back(task);
    _sltasks.unlock();

    return true;
  }

  bool SchedulerImpl<Dummy>::removeTask(task::Task *task)
  {
    _sltasks.lock();
    if (!task->getStatus(task::RUNNING))
    {
      _sltasks.unlock();
      return false;
    }

    task->unsetStatus(task::RUNNING);

    for (u32 i = 0; i < cpu::number; i++)
      if (cpu::cpus[i]->current_task == task)
      {
        task->setStatus(task::UNSCHEDULE_ME);

        _sltasks.unlock();
        return true;
      }

    _tasks.erase(task);
    _sltasks.unlock();

    return true;
  }

  void SchedulerImpl<Dummy>::initSchedule()
  {
    _sltasks.lock();

    if (_tasks.empty())
    {
      cpu::myself->current_task = 0;
      _sltasks.unlock();

      task::manager.idle();
    }

    task::Task* task_to = _tasks.pop_front();
    cpu::myself->current_task = task_to;

    _sltasks.unlock();

    task::manager.switchToUser(task_to);
  }

  void SchedulerImpl<Dummy>::directSchedule(task::Task *task,
      irq::RegsDump *curDump)
  {
    task::Task* task_from = cpu::myself->current_task;
    task::Task* task_to = task;

    _sltasks.lock();

    if (task_from)
      _tasks.push_back(task_from);
    cpu::myself->current_task = task_to;

    _sltasks.unlock();

    task::manager.switchTo(task_from, task_to, curDump);
  }

  void SchedulerImpl<Dummy>::schedule()
  {
    task::Task* task_from = cpu::myself->current_task;
    task::Task* task_to;

    _sltasks.lock();
    if (_tasks.empty())
    {
      /* Idle case */
      if (task_from && task_from->unsetAndCheckStatus(task::UNSCHEDULE_ME))
      {
        cpu::myself->current_task = 0;
        _sltasks.unlock();

        task::manager.idle();
      }

      return;
    }

    if (task_from && task_from->unsetAndCheckStatus(task::UNSCHEDULE_ME))
    {
      _tasks.push_back(task_from);
    }

    task_to = _tasks.pop_front();
    cpu::myself->current_task = task_to;
    _sltasks.unlock();

    task::manager.switchTo(task_from, task_to,
        irq::manager.getCurrentRegsDump());
  }
}
