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
      void init()
      {
        arch.init();
      }

      void initAp()
      {
        arch.initAp();
      }

      void updateCurrentTime(Task *task);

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
