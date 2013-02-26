/*
 * File: gdt_manager.cc
 * Author: Julien Freche <julien.freche@lse.epita.fr> 
 *
 * Description: Class implementation that manages the gdt
 *
 */

#include <x86/gdt_manager.hh>

void GDTManager::setGate(u32 index, u32 base, u32 limit, u8 access, u8 granularity)
{
  if (index >= GDT_SIZE)
    return;

  _gdt[index].base_addr_0_15 = (base & 0xFFFF);
  _gdt[index].base_addr_16_23 = (base >> 16) & 0xFF;
  _gdt[index].base_addr_24_31 = (base >> 24) & 0xFF;
  _gdt[index].seg_limit_0_15 = (limit & 0xFFFF);
  _gdt[index].granularity = (limit >> 16) & 0x0F;
  _gdt[index].granularity |= granularity & 0xF0;
  _gdt[index].access = access;
}

void GDTManager::applyGDT()
{
  _gdt_ptr.limit = (sizeof (struct GDTEntry) * GDT_SIZE) - 1;

#ifdef MIKRO64
  _gdt_ptr.base_addr = (u64)&_gdt;
#else
  _gdt_ptr.base_addr = (u32)&_gdt;
#endif

  LGDT(_gdt_ptr);

  SET_DS(SEG_SELECTOR(2, 0, 0)); // Kernel Data
  SET_SS(SEG_SELECTOR(2, 0, 0)); // Kernel Stack
  SET_ES(SEG_SELECTOR(2, 0, 0));
  SET_FS(SEG_SELECTOR(2, 0, 0));
  SET_GS(SEG_SELECTOR(2, 0, 0));

  SET_CS(SEG_SELECTOR(1, 0, 0)); // Kernel Code
}

void GDTManager::initDefaultGDT()
{
  setGate(0, 0, 0, 0, 0);
  setGate(1, 0, 0xFFFFFFFF, 0x98, 0xcf);
  setGate(2, 0, 0xFFFFFFFF, 0x92, 0xcf);
  applyGDT();
}
