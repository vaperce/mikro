#include <task_manager.hh>

namespace task
{
  TaskManager::TaskManager()
    : _current(0)
  {
  }

  void TaskManager::updateCurrentTime()
  {
    Task *task = _current;
   
    if (!task)
      return;

    /* FIXME update time */
  }
}
