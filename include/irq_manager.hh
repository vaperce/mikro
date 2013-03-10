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

namespace irq
{
  struct RegsDump
  {
  }__attribute__((packed));

  typedef void (*irq_handler)(struct RegsDump* regs);

  class IRQManager
  {
    public:
      virtual void init() = 0;
      virtual bool setHandler(u32 num, irq_handler h) = 0;
      virtual RegsDump* getCurrentRegsDump() = 0;
  };

  extern IRQManager* manager;
}

#endif /* !IRQ_MANAGER_HH_ */
