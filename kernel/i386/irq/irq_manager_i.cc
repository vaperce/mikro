/*
 * File: irq_manager_i.cc
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: Irq manager for i386
 *
 */

#include <compiler_tools.hh>
#include <logger.hh>
#include <errors.hh>
#include <arch/gdt_manager.hh>

#include <arch/asm.hh>
#include <arch/irq_manager_i.hh>
#include <irq_manager.hh>
#include <syscall.hh>

static irq::irq_handler _handler_table[IRQ_VECTOR_SIZE];

#define IRQ_ASM_HANDLER(Name, Num, Instr) \
extern "C" void Name (void);
#include "irq_asm_handler.def"
#undef IRQ_ASM_HANDLER

extern "C" void __noreturn generalFault(struct irq::RegsDump*)
{
  log::fatal("IRQ") << "General Protection Fault";
  panic();
}

extern "C" void __noreturn doubleFault(struct irq::RegsDump*)
{
  log::fatal("IRQ") << "Double Fault";
  panic();
}

extern "C" void pageFault(struct irq::RegsDump* regs)
{
  irq::ErrorCodePageFault *error;
  irq::RegsDumpI386 *regsi;

  regsi = static_cast<irq::RegsDumpI386*>(regs);
  error = reinterpret_cast<irq::ErrorCodePageFault*>(&regsi->err_code);

  log::err("IRQ") << "Page Fault at: 0x" << dsp::hex << asmf::regs::get_cr2() << dsp::dec;
  log::err("IRQ") << "\tPresent: " << (error->present? "Yes" : "No");
  log::err("IRQ") << "\tAccess mode: " << (error->wr ? "write" : "read");
  log::err("IRQ") << "\tCaused by: " << (error->us ? "user" : "system");

  /* FIXME: page fault reparation */
  log::fatal("IRQ") << "Page fault recovery not implemented";
  panic();
}

namespace irq
{

void IRQManagerImpl<i386>::init()
{
  log::info("IRQ") << "init";
  for (unsigned int i = 0; i < IRQ_VECTOR_SIZE; i++)
    _handler_table[i] = 0;

#define IRQ_ASM_HANDLER(Name, Num, Instr) \
  _fillIdt(Num, (size_t)Name, 0);
#include "irq_asm_handler.def"
#undef IRQ_ASM_HANDLER

  // Load the syscall stub
  _fillIdt(SYSCALL_GATE, (size_t)syscall_entry, 3);

  _idt_ptr.limit = (sizeof (struct Idt) * IRQ_VECTOR_SIZE) - 1;
  _idt_ptr.base = (u32)&_idt_table;
  asmf::irq::lidt(reinterpret_cast<void*>(&_idt_ptr));

  pic_manager.init();
  pit_manager.init();

  /* set default exceptions */
  setHandler(0x8, doubleFault);
  setHandler(0xD, generalFault);
  setHandler(0xE, pageFault);
}

void IRQManagerImpl<i386>::initAp()
{
  asmf::irq::lidt(reinterpret_cast<void*>(&_idt_ptr));
  pic_manager.init();
  pit_manager.init();
}

bool IRQManagerImpl<i386>::setHandler(u32 num, irq_handler h)
{
  if (num >= IRQ_VECTOR_SIZE)
    return false;
  if (num >= PIC_MASTER_INTR &&
      num < PIC_MASTER_INTR + PIC_IRQ_TABLE_SIZE &&
      _handler_table[num])
    pic_manager.setHandler(num - PIC_MASTER_INTR, h);
  else
    _handler_table[num] = h;
  return true;
}

void IRQManagerImpl<i386>::_fillIdt(u32 idx, size_t offset, u8 dpl)
{
  if (idx >= IRQ_VECTOR_SIZE)
    return;

  _idt_table[idx].off_0_15 = offset & 0xffff;
  _idt_table[idx].seg_select = SEG_SELECTOR(1, 0, 0); // Kernel Code segment
  _idt_table[idx].constant1 = 0;
  _idt_table[idx].t = 0; // Interruption
  _idt_table[idx].constant2 = 0x3;
  _idt_table[idx].d = 1; // 32 bits
  _idt_table[idx].constant3 = 0;
  _idt_table[idx].dpl = dpl; // Privilege
  _idt_table[idx].present = 1;
  _idt_table[idx].off_16_31 = (offset >> 16) & 0xffff;
}

void IRQManagerImpl<i386>::_zeroIdt(u32 idx)
{
  if (idx > IRQ_VECTOR_SIZE)
    return;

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

RegsDump* IRQManagerImpl<i386>::getCurrentRegsDump()
{
  return _cur_regs;
}

void IRQManagerImpl<i386>::setCurrentRegsDump(RegsDump *regs)
{
  _cur_regs = regs;
}

}

extern "C" __asmcall void idtDispatcher(struct irq::RegsDumpI386* dump)
{
  irq::manager.arch.setCurrentRegsDump(dump);

  if (_handler_table[dump->int_num])
    _handler_table[dump->int_num](dump);
  else
  {
    log::warn("IRQ") << "Unhandled Interruption : " << dump->int_num;
  }

  irq::manager.arch.setCurrentRegsDump(0);
}
