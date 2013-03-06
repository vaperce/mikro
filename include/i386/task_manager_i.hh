#ifndef TASK_MANAGER_I_HH_
# define TASK_MANAGER_I_HH_

namespace task
{
  struct TaskI386 : public Task
  {

  };

  class TaskManagerI386
  {
    virtual void switchTo(Task *task);
  };
}

#endif /* TASK_MANAGER_I_HH_ */
