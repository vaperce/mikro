#ifndef TASK_MANAGER_HH_
# define TASK_MANAGER_HH_

namespace task
{
  struct Task
  {
  };

  class TaskManager
  {
    public:
      virtual void switchTo(Task *task) = 0;
  };

  extern TaskManager * manager;
}

#endif /* TASK_MANAGER_HH_ */
