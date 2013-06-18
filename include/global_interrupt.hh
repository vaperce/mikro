/*
 * File: global_interrupt.hh
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: Global interruption management
 *
 */

#ifndef GLOBAL_INTERRUPT_HH_
# define GLOBAL_INTERRUPT_HH_

# include <types.hh>

namespace irq
{
  class GlobalInterruptManager
  {
    public:
      virtual ~GlobalInterruptManager() {};
      virtual void init() = 0;
      virtual void disable() = 0;
      virtual void mask(u8 intr) = 0;
      virtual void unmask(u8 intr) = 0;
  };

  extern GlobalInterruptManager* intr_manager;
}

#endif /* !GLOBAL_INTERRUPT_HH_ */
