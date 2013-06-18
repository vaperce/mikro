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
# include <global_interrupt.hh>

# define PIC_MASTER_PA 0x20
# define PIC_MASTER_PB 0x21
# define PIC_SLAVE_PA 0xA0
# define PIC_SLAVE_PB 0xA1

# define PIC_MASTER_INTR 0x40
# define PIC_SLAVE_INTR 0x50

# define PIC_IRQ_TABLE_SIZE 16

namespace irq
{
  class PicManager: public GlobalInterruptManager
  {
    public:
      virtual void init();
      virtual void mask(u8 num);
      virtual void unmask(u8 num);
      virtual void disable();
      void setHandler(unsigned char num, irq_handler f);
      static void acknowledge(u8 pic);
  };
}

#endif /* !PIC_MANAGER_HH_ */
