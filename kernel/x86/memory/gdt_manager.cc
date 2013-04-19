/*
 * File: gdt_manager.cc
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: Class implementation that manages the gdt
 *
 */

#include <arch/asm.hh>
#include <arch/gdt_manager.hh>

void GDTManager::setGate(u32 index, u32 base, u32 limit, u8 access, u8 granularity)
{
  if (index >= GDT_SIZE)
    return;

  _gdt[index].base_addr_0_15 = (base & 0xFFFF);
  _gdt[index].base_addr_16_23 = (base >> 16) & 0xFF;
  _gdt[index].base_addr_24_31 = (base >> 24) & 0xFF;
  _gdt[index].seg_limit_0_15 = (limit & 0xFFFF);
  _gdt[index].seg_limit_16_19 = (limit >> 16);
  _gdt[index].granularity = granularity;
  _gdt[index].op_size = 1;
  _gdt[index].access = access;
  _gdt[index].present = 1;
  _gdt[index].avl = 0;
  _gdt[index].l = 0;
}

void GDTManager::applyGDT()
{
  _gdt_ptr.limit = (sizeof (struct GDTEntry) * GDT_SIZE) - 1;

#ifdef MIKRO64
  _gdt_ptr.base_addr = (u64)&_gdt;
#else
  _gdt_ptr.base_addr = (u32)&_gdt;
#endif

  asmf::mem::lgdt(reinterpret_cast<void*>(&_gdt_ptr));

  asmf::regs::set_ds(SEG_SELECTOR(2, 0, 0));
  asmf::regs::set_ss(SEG_SELECTOR(2, 0, 0));
  asmf::regs::set_es(SEG_SELECTOR(2, 0, 0));
  asmf::regs::set_fs(SEG_SELECTOR(2, 0, 0));
  asmf::regs::set_gs(SEG_SELECTOR(2, 0, 0));

  asmf::regs::set_cs(SEG_SELECTOR(1, 0, 0)); // Kernel Code
}

void GDTManager::initAp()
{
  applyGDT();
}

void GDTManager::initDefaultGDT()
{
  setGate(0, 0, 0, 0, 0);
  setGate(1, 0, 0xFFFFFFFF, GDT_CODE_ACCESS, 0x1);
  setGate(2, 0, 0xFFFFFFFF, GDT_DATA_ACCESS, 0x1);
  applyGDT();
}
