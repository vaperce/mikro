#ifndef TASK_MANAGER_HH_
# define TASK_MANAGER_HH_

namespace task
{
  struct Task
  {
  };

  class TaskManager
  {
    virtual void switchTo(Task *task) = 0;

  };
}

#endif /* TASK_MANAGER_HH_ */
