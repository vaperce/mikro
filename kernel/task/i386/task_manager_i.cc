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

  void TaskManagerI386::switchTo(Task *task_from, Task *task_to)
  {
    TaskI386 *task_to_i = reinterpret_cast<TaskI386*>(task_to);
    TaskI386 *task_from_i = reinterpret_cast<TaskI386*>(task_from);
    irq::RegsDumpI386 *cur_regs;
      
    /* 1 */  
    cur_regs = reinterpret_cast<irq::RegsDumpI386*>(irq::manager->getCurrentRegsDump());
    memcpy(cur_regs, &task_from_i->regs, sizeof (irq::RegsDumpI386));

    /* 2 */

    /* FIXEM */

    /* 3 */

    /* 4 */

    /* 5 */

    /* 6 - 7 */


  }
}
