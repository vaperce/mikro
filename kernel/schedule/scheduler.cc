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

  task->setStatus(task::RUNNING);
  if (!task->initPid())
    return false;

  _slTasks.lock();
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
  task->unsetStatus(task::RUNNING);
  _algo.removeTask(task);
}

bool Scheduler::changeStatus(task::Task *task, u32 status)
{
  switch (status)
  {
    case task::RUNNING:
      if (task->setAndCheckStatus(task::RUNNING))
      {
        task->unsetStatus(task::RUNNING);
        return false;
      }

      _algo.addTask(task);
      break;

    case task::ASLEEP:
      if (!(task->unsetAndCheckStatus(task::RUNNING)))
      {
        task->setStatus(task::RUNNING);
        return false;
      }

      _algo.removeTask(task);
      break;

    default:
      return false;
  }

  return true;
}

}
