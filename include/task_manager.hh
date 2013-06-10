#ifndef TASK_MANAGER_HH_
# define TASK_MANAGER_HH_

# include <types.hh>
# include <paging.hh>
# include <arch/task_manager_i.hh>

namespace task
{

  struct TaskManager
  {
    void init()
    {
      arch.init();
    }

    void updateCurrentTime(Task *task);

    __noreturn void idle()
    {
      arch.idle();
    }

    TaskManagerImpl<ARCH> arch;
  };

  extern TaskManager manager;
}

#endif /* TASK_MANAGER_HH_ */
