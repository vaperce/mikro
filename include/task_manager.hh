#ifndef TASK_MANAGER_HH_
# define TASK_MANAGER_HH_

# include <types.hh>
# include <paging.hh>
# include <arch/task_manager_i.hh>

namespace task
{

  class TaskManager
  {
    public:
      inline void init()
      {
        arch.init();
      }

      void updateCurrentTime(Task *task);

      void switchToUser(Task *task)
      {
        arch.switchToUser(task);
      }

      void switchTo(Task *task_from, Task *task_to, irq::RegsDump *curDump)
      {
        arch.switchTo(task_from, task_to, curDump);
      }

      __noreturn void idle()
      {
        arch.idle();
      }

    private:
      TaskManagerImpl<ARCH> arch;
  };

  extern TaskManager manager;
}

#endif /* TASK_MANAGER_HH_ */
