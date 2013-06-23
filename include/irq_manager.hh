/*
 * File: irq_manager.hh
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: Abstract irq manager
 *
 */

#ifndef IRQ_MANAGER_HH_
# define IRQ_MANAGER_HH_

# include <types.hh>
# include <config.hh>
# include <irq_common.hh>
# include <interrupt.hh>
# include <arch/irq_manager_i.hh>

namespace irq
{
  class IRQManager
  {
    public:
      inline void init()
      {
        arch.init();
      }

      inline void initAp()
      {
        arch.initAp();
      }

      inline bool setHandler(u32 num, irq_handler h)
      {
        return arch.setHandler(num, h);
      }

      RegsDump* getCurrentRegsDump()
      {
        return arch.getCurrentRegsDump();
      }

      bool setInterrupt(u32 num, Interrupt* i)
      {
        return arch.setInterrupt(num, i);
      }

      Interrupt* getInterrupt(u32 num)
      {
        return arch.getInterrupt(num);
      }

      IRQManagerImpl<ARCH> arch;
  };

  extern IRQManager manager;
}

#endif /* !IRQ_MANAGER_HH_ */
