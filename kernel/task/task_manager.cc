#include <task_manager.hh>

namespace task
{
  TaskManager::TaskManager()
  {
  }

  void TaskManager::updateCurrentTime(Task *task)
  {
    if (!task)
      return;

    /* FIXME update time */
  }
}
