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

void Scheduler::changeStatus(task::Task *task, u32 status)
{
  switch (status)
  {
    case task::RUNNING:
      // TODO
      break;

    case task::ASLEEP:
      // TODO
      break;

    case task::ALLOW_RECEIVE:
      task->status |= task::ALLOW_RECEIVE;
      break;

    default:
      break;
  }
}

}
