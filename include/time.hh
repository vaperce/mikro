/*
 * File: time.hh
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: Generic time management
 *
 */

#ifndef TIME_HH_
# define TIME_HH_

# include <config.hh>
# include <arch/time_i.hh>

namespace time
{
  class TimeManager
  {
    public:
      // Return the number of ticks till startup
      inline u64 getTickCount()
      {
        return arch.getTickCount();
      }

    TimeManagerImpl<ARCH_GENERIC> arch;
  };

  extern TimeManager manager;
}

#endif /* !TIME_HH_ */
