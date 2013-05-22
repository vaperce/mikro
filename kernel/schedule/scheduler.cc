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

}
