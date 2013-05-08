#ifndef TASK_HH_
# define TASK_HH_

# include <paging.hh>
# include <types.hh>

namespace task
{
  enum Status
  {
    ASLEEP = 0x0,
    RUNNING = 0x1,

    ALLOW_RECEIVE = 0x2
  };

  struct Task
  {
    /* env */
    mem::AddressSpace* as;
    u32 status;

    /* Time management */
    uint64_t          run_start;
    uint32_t          run_time;
  };

}

#endif /* !TASK_HH_ */
