#ifndef TASK_MANAGER_I_HH_
# define TASK_MANAGER_I_HH_

# include <task_manager.hh>
# include <i386/irq_manager_i.hh>

namespace task
{
  struct TaskI386 : public Task
  {
    irq::RegsDumpI386 regs;
  };

  class TaskManagerI386 : public TaskManager
  {
    public:
      virtual void switchTo(Task *task);
  };
}

#endif /* TASK_MANAGER_I_HH_ */
