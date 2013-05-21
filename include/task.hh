#ifndef TASK_HH_
# define TASK_HH_

# include <list_embedded.hh>
# include <paging.hh>
# include <types.hh>

namespace task
{
  enum Status
  {
    ASLEEP = 0x0,
    RUNNING = 0x1,

    ALLOW_RECEIVE = 0x2,
    UNSCHEDULE_ME = 0x4
  };

  struct Task
    : ListEmbeddedItem<Task>
  {
    /* env */
    size_t pid;
    mem::AddressSpace* as;
    u32 status;

    /* IPC */
    void *receive_vaddr;
    size_t receive_size;

    /* Time management */
    uint64_t          run_start;
    uint32_t          run_time;
  };

}

#endif /* !TASK_HH_ */
