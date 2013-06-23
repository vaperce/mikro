/*
 * File: interrupt.hh
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: Interruption
 *
 */

#ifndef INTERRUPT_HH_
# define INTERRUPT_HH_

# include <irq_common.hh>
# include <interrupt_controller.hh>

namespace irq
{
  struct Interrupt
  {
    Interrupt()
      : handler (0)
    {
    }

    virtual ~Interrupt() {};

    virtual inline bool handle(struct RegsDump* regs)
    {
      if (handler)
      {
        handler(regs);
        return true;
      }
      return false;
    }

    virtual inline void eoi(u8)
    {
    }

    irq_handler handler;
  };

  struct InterruptFromController: public Interrupt
  {
    InterruptFromController(InterruptController* c)
      : Interrupt(), controller (c)
    {
    }

    virtual inline void eoi(u8 intr)
    {
      controller->acknowledge(intr);
    }

    InterruptController* controller;
  };

  struct InterruptFromControllerNAK: public InterruptFromController
  {
    InterruptFromControllerNAK(InterruptController* c)
      : InterruptFromController(c)
    {
    }

    virtual inline void eoi(u8)
    {
    }
  };
};

#endif /* !INTERRUPT_HH_ */
