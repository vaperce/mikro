#include <task.hh>
#include <task_manager.hh>

namespace task
{

  TaskManager manager;
  size_t Task::_lastPid = 0;

  void TaskManager::updateCurrentTime(Task *task)
  {
    if (!task)
      return;

    /* FIXME update time */
  }
}
