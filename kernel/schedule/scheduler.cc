#include <scheduler.hh>

extern "C" void schedule(struct irq::RegsDump *regs)
{
  scheduler::scheduler.schedule(regs);
}

namespace scheduler
{

Scheduler scheduler;

bool Scheduler::add(task::Task *task)
{
  _slTasks.lock();
  Pair<Map<size_t, task::Task *>::Iterator, bool> insert_res =
    _tasks.insert(make_pair(task->getPid(), task));

  if (insert_res.first == _tasks.end())
  {
    _slTasks.unlock();
    return false;
  }

  _slTasks.unlock();

  _algo.addTask(task);
  return true;
}

}
