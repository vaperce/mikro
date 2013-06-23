/*
 * File: pic_manager.hh
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: Class that manages the 8259PIC
 *
 */

#ifndef PIC_MANAGER_HH_
# define PIC_MANAGER_HH_

# include <types.hh>
# include <irq_common.hh>
# include <interrupt_controller.hh>

# define PIC_MASTER_PA 0x20
# define PIC_MASTER_PB 0x21
# define PIC_SLAVE_PA 0xA0
# define PIC_SLAVE_PB 0xA1

# define PIC_INPUTS 8

# define PIC_ACK 0x20

namespace irq
{
  class PicManager: public InterruptController
  {
    public:
      virtual void init();
      virtual void mask(u8 num);
      virtual void unmask(u8 num);
      virtual void disable();
      virtual void acknowledge(u8 intr);
  };
}

#endif /* !PIC_MANAGER_HH_ */
