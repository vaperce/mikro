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

void PicManager::init()
{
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

void PicManager::mask(u8 num)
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

void PicManager::acknowledge(u8 pic)
{
  asmf::io::outb(pic, (char)0x20);
}

}
