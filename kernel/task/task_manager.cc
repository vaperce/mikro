#include <task_manager.hh>

namespace task
{
  TaskManager::TaskManager()
    : _current(0)
  {
  }

  void TaskManager::updateCurrentTime(Task *task)
  {
    if (!task)
      return;

    /* FIXME update time */
  }
}
