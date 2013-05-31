/*
 * File: pic_manager.cc
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: Class that manages the 8259PIC
 *
 */

#include <arch/asm.hh>
#include <arch/irq_manager_i.hh>
#include <arch/pic_manager.hh>

#include <irq_manager.hh>

namespace irq
{

static irq_handler _irq_handler_table[PIC_IRQ_TABLE_SIZE];

static void picIrqHandler(struct RegsDump *regsd)
{
  struct RegsDumpI386* regs = reinterpret_cast<struct RegsDumpI386*>(regsd);

  if (regs->int_num < PIC_SLAVE_INTR)
  {
    if (_irq_handler_table[regs->int_num - PIC_MASTER_INTR])
      _irq_handler_table[regs->int_num - PIC_MASTER_INTR](regs);

    /* PIC Acknowledge */
    asmf::io::outb(PIC_MASTER_PA, (char)0x20);
  }
  else
  {
    if (_irq_handler_table[regs->int_num - PIC_SLAVE_INTR + 8])
      _irq_handler_table[regs->int_num - PIC_SLAVE_INTR + 8](regs);

    asmf::io::outb(PIC_SLAVE_PA, (char)0x20);
  }
}

static void picSetHandlers()
{
  unsigned int i = 0;

  for (; i < (PIC_IRQ_TABLE_SIZE / 2); i++)
  {
    irq::manager.setHandler(PIC_MASTER_INTR + i, picIrqHandler);
    irq::manager.setHandler(PIC_SLAVE_INTR + i, picIrqHandler);
  }
}

void PicManager::init()
{
  picSetHandlers();

  /* ICW1 */
  asmf::io::outb((char)PIC_MASTER_PA, (char)0x11); /* Cascade mode, edge triggered, ICW4 on */
  asmf::io::outb(PIC_SLAVE_PA, (char)0x11);
  /* ICW2 */
  asmf::io::outb((char)PIC_MASTER_PB, (char)PIC_MASTER_INTR); /* 0x40 for the first intr */
  asmf::io::outb(PIC_SLAVE_PB, (char)PIC_SLAVE_INTR);
  /* ICW3 */
  asmf::io::outb((char)PIC_MASTER_PB, (char)0x04); /* PIC slave is on port 2 of the master*/
  asmf::io::outb(PIC_SLAVE_PB, (char)0x02);
  /* ICW4 */
  asmf::io::outb((char)PIC_MASTER_PB, (char)0x01); /* Basic configuration */
  asmf::io::outb(PIC_SLAVE_PB, (char)0x01);

  /* Mask all IRQs */
  asmf::io::outb((char)PIC_MASTER_PB, (char)0xff);
  asmf::io::outb(PIC_SLAVE_PB, (char)0xff);
}

void PicManager::unmaskIrq(char num)
{
  unsigned char actual = 0;

  if (num < 8)
  {
    actual = asmf::io::inb(PIC_MASTER_PB);
    asmf::io::outb(PIC_MASTER_PB, (char)(actual & ~(1 << num)));
  }
  else if (num < 16)
  {
    actual = asmf::io::inb(PIC_SLAVE_PB);
    asmf::io::outb(PIC_SLAVE_PB, (char)(actual & ~(1 << (num - 8))));
  }
}

void PicManager::maskIrq(char num)
{
  unsigned char actual = 0;

  if (num < 8)
  {
    actual = asmf::io::inb(PIC_MASTER_PB);
    asmf::io::outb(PIC_MASTER_PB, (char)(actual | (1 << num)));
  }
  else if (num < 16)
  {
    actual = asmf::io::inb(PIC_SLAVE_PB);
    asmf::io::outb(PIC_SLAVE_PB, (char)(actual | (1 << (num - 8))));
  }
}

void PicManager::setHandler(unsigned char num, irq_handler f)
{
  if (num < PIC_IRQ_TABLE_SIZE)
  {
    _irq_handler_table[num] = f;
    unmaskIrq(num);
  }
}

void PicManager::acknowledge(u32 irq)
{
  if (irq < 6)
    asmf::io::outb(PIC_MASTER_PA, (char)0x20);
  else
    asmf::io::outb(PIC_SLAVE_PA, (char)0x20);
}

}
