/*
 * File: pic_manager.cc
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: Class that manages the 8259PIC
 *
 */

#include <logger.hh>
#include <arch/asm.hh>
#include <arch/irq_manager_i.hh>
#include <arch/pic_manager.hh>

#include <irq_manager.hh>

namespace irq
{

void PicManager::init()
{
  for (u8 i = 0; i < PIC_INPUTS * 2; i++)
  {
    InterruptFromController* ic = new InterruptFromController(this);
    irq::manager.setInterrupt(IRQ_VECTOR_PIC_MASTER_BASE + i, ic);
  }

  /* ICW1 */
  asmf::io::outb(PIC_MASTER_PA, (char)0x11); /* Cascade mode, edge triggered, ICW4 on */
  asmf::io::outb(PIC_SLAVE_PA, (char)0x11);
  /* ICW2 */
  asmf::io::outb(PIC_MASTER_PB, (char)IRQ_VECTOR_PIC_MASTER_BASE);
  asmf::io::outb(PIC_SLAVE_PB, (char)IRQ_VECTOR_PIC_SLAVE_BASE);
  /* ICW3 */
  asmf::io::outb(PIC_MASTER_PB, (char)0x04); /* PIC slave is on port 2 of the master*/
  asmf::io::outb(PIC_SLAVE_PB, (char)0x02);
  /* ICW4 */
  asmf::io::outb(PIC_MASTER_PB, (char)0x01); /* Basic configuration */
  asmf::io::outb(PIC_SLAVE_PB, (char)0x01);

  /* Mask all IRQs */
  asmf::io::outb(PIC_MASTER_PB, (char)0xff);
  asmf::io::outb(PIC_SLAVE_PB, (char)0xff);
}

void PicManager::disable()
{
  /* Mask all IRQs */
  asmf::io::outb(PIC_MASTER_PB, (char)0xff);
  asmf::io::outb(PIC_SLAVE_PB, (char)0xff);
}

void PicManager::unmask(u8 num)
{
  unsigned char actual = 0;

  num -= IRQ_VECTOR_PIC_MASTER_BASE;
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
  else
  {
    log::err("PIC") << "Incorrect IRQ to mask";
  }
}

void PicManager::mask(u8 num)
{
  unsigned char actual = 0;

  num -= IRQ_VECTOR_PIC_MASTER_BASE;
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
  else
  {
    log::err("PIC") << "Incorrect IRQ to mask";
  }

}

void PicManager::acknowledge(u8 intr)
{
  intr -= IRQ_VECTOR_PIC_MASTER_BASE;

  if (intr < 8)
  {
    asmf::io::outb(PIC_MASTER_PA, PIC_ACK);
  }
  else if (intr < 16)
  {
    asmf::io::outb(PIC_MASTER_PA, PIC_ACK);
    asmf::io::outb(PIC_SLAVE_PA, PIC_ACK);
  }
  else
  {
    log::err("PIC") << "Bad EOI";
  }
}

}
