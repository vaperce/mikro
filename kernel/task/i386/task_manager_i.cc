#include <i386/task_manager_i.hh>

namespace task
{
  void TaskManagerI386::switchTo(Task *task)
  {
    TaskI386 *taski = reinterpret_cast<TaskI386*>(task);

    /* FIXME */
    (void)taski;
  }
}
