/*
 * File: irq_manager_i.cc
 * Author: Julien Freche <julien.freche@lse.epita.fr> 
 *
 * Description: Irq manager for i386
 *
 */

#include <x86/gdt_manager.hh>

#include <i386/irq_manager_i.hh>

namespace irq
{

IRQManagerI386 mananger_x86;
IRQManager* manager = &mananger_x86;

static irq_handler _handler_table[IRQ_VECTOR_SIZE];

void IRQManagerI386::init()
{
  for (unsigned int i = 0; i < IRQ_VECTOR_SIZE; i++)
  {
    _zeroIdt(i);
    _handler_table[i] = 0;
  }

  _idt_ptr.limit = (sizeof (struct Idt) * IRQ_VECTOR_SIZE) - 1;
  _idt_ptr.base = (u32)&_idt_table;
  LIDT(_idt_ptr);
  STI();
}

bool IRQManagerI386::setHandler(u32 num, irq_handler h)
{
  if (num >= IRQ_VECTOR_SIZE)
    return false;
  _handler_table[num] = h;
  return true;
}

void IRQManagerI386::_fillIdt(u32 idx, size_t offset)
{
  _idt_table[idx].off_0_15 = offset & 0xffff;
  _idt_table[idx].seg_select = SEG_SELECTOR(1, 0, 0); // Kernel Code segment
  _idt_table[idx].constant1 = 0;
  _idt_table[idx].t = 0; // Interruption
  _idt_table[idx].constant2 = 0x3;
  _idt_table[idx].d = 1; // 32 bits
  _idt_table[idx].constant3 = 0;
  _idt_table[idx].dpl = 0; // Privilege
  _idt_table[idx].present = 1;
  _idt_table[idx].off_16_31 = (offset >> 16) & 0xffff;
}

void IRQManagerI386::_zeroIdt(u32 idx)
{
  _idt_table[idx].off_0_15 = 0;
  _idt_table[idx].seg_select = 0;
  _idt_table[idx].constant1 = 0;
  _idt_table[idx].t = 0;
  _idt_table[idx].constant2 = 0;
  _idt_table[idx].d = 0;
  _idt_table[idx].constant3 = 0;
  _idt_table[idx].dpl = 0;
  _idt_table[idx].present = 0;
  _idt_table[idx].off_16_31 = 0;
}

}
