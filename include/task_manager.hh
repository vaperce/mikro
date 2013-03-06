#ifndef TASK_MANAGER_HH_
# define TASK_MANAGER_HH_

# include <types.hh>

namespace task
{
  struct Task
  {
    /* Time management */
    uint64_t          run_start;
    uint32_t          run_time;
  };

  class TaskManager
  {
    public:
      TaskManager();
      virtual void init() = 0;
      virtual void updateCurrentTime();
      virtual void switchTo(Task *task) = 0;

    private:
      Task *_current;
  };

  extern TaskManager * manager;
}

#endif /* TASK_MANAGER_HH_ */
