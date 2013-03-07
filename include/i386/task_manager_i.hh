#ifndef TASK_MANAGER_I_HH_
# define TASK_MANAGER_I_HH_

# include <task_manager.hh>
# include <i386/irq_manager_i.hh>
# include <i386/asm.hh>
# include <cstring.hh>

namespace task
{
  struct TaskI386 : public Task
  {
    /* Env */
    irq::RegsDumpI386   regs;

    /* Memory */
    uint32_t            cr3;
  };

  class TaskManagerI386 : public TaskManager
  {
    public:
      TaskManagerI386();
      virtual void init();
      virtual void switchTo(Task *from, Task *to);
  };
}

#endif /* TASK_MANAGER_I_HH_ */
