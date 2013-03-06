#include <i386/task_manager_i.hh>

namespace task
{
  TaskManagerI386 manager_i386;
  TaskManager *manager = &manager_i386;

  TaskManagerI386::TaskManagerI386() : TaskManager()
  {
  }

  /*
   * 1 - Set tss
   */

  void TaskManagerI386::init()
  {
  }

  /* 1 - Save curent task
   * 2 - Set kernel stack in tss
   * 3 - Set environement in stack
   * 4 - Acknolegde interrutpion
   * 5 - Set CR3
   * 6 - Set register from stack
   * 7 - IRET
   */

  void TaskManagerI386::switchTo(Task *task)
  {
    TaskI386 *taski = reinterpret_cast<TaskI386*>(task);

    /* FIXME */
    (void)taski;


  }
}
