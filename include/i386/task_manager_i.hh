#ifndef TASK_MANAGER_I_HH_
# define TASK_MANAGER_I_HH_

# include <task_manager.hh>

namespace task
{
  struct TaskI386 : public Task
  {

  };

  class TaskManagerI386 : public TaskManager
  {
    public:
      virtual void switchTo(Task *task);
  };
}

#endif /* TASK_MANAGER_I_HH_ */
