#ifndef TASK_HH_
# define TASK_HH_

# include <paging.hh>
# include <types.hh>

namespace task
{

  struct Task
  {
    /* env */
    mem::AddressSpace* as;

    /* Time management */
    uint64_t          run_start;
    uint32_t          run_time;
  };

}

#endif /* !TASK_HH_ */
