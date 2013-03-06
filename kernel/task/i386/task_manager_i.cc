#include <i386/task_manager_i.hh>

namespace task
{
  TaskManagerI386 manager_i386;
  TaskManager *manager = &manager_i386;

  void TaskManagerI386::switchTo(Task *task)
  {
    TaskI386 *taski = reinterpret_cast<TaskI386*>(task);

    /* FIXME */
    (void)taski;
  }
}
