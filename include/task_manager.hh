#ifndef TASK_MANAGER_HH_
# define TASK_MANAGER_HH_

# include <types.hh>
# include <paging.hh>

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
      virtual void updateCurrentTime(Task *task);
      virtual void switchTo(Task *task_from, Task *task_to) = 0;
      virtual Task* build(uint32_t entry, u8 dpl) = 0;
      virtual Task* build(mem::AddressSpace* as, uint32_t entry, u8 dpl) = 0;
  };

  extern TaskManager * manager;
}

#endif /* TASK_MANAGER_HH_ */
