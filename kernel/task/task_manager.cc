#include <task.hh>
#include <task_manager.hh>

namespace task
{

  TaskManager manager;

  void TaskManager::updateCurrentTime(Task *task)
  {
    if (!task)
      return;

    /* FIXME update time */
  }
}
