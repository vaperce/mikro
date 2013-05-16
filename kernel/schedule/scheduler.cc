#include <scheduler.hh>

extern "C" void schedule(void)
{
  scheduler::scheduler.schedule();
}

namespace scheduler
{

Scheduler scheduler;

bool Scheduler::add(task::Task *task)
{
  size_t pid;

  _slTasks.lock();

  task->status = task::RUNNING;
  if (!getNewPID(pid))
  {
    _slTasks.unlock();
    return false;
  }

  task->pid = pid;
  Pair<Map<size_t, task::Task *>::Iterator, bool> insert_res =
    _tasks.insert(make_pair(pid, task));

  if (!insert_res.second)
  {
    _slTasks.unlock();
    return false;
  }

  _slTasks.unlock();

  _algo.addTask(task);
  return true;
}

void Scheduler::remove(task::Task *task)
{
  _algo.removeTask(task);
  task->status &= ~task::RUNNING;
}

bool Scheduler::changeStatus(task::Task *task, u32 status)
{
  switch (status)
  {
    case task::RUNNING:
      if ((task->status & task::RUNNING))
        return false;

      _algo.addTask(task);
      task->status |= task::RUNNING;
      break;

    case task::ASLEEP:
      if (!(task->status & task::RUNNING))
        return false;

      _algo.removeTask(task);
      task->status &= ~task::RUNNING;
      break;

    default:
      return false;
  }

  return true;
}

}
