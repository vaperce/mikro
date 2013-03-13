/*
 * File: lapic_manager.cc 
 * Author: Julien Freche <julien.freche@lse.epita.fr> 
 *
 * Description: Manage the local apic for each CPU
 *
 */

#include <paging.hh>
#include <logger.hh>

#include <x86/lapic_manager.hh>

namespace smp
{

LAPICManager::LAPICManager(void* addr)
  : _addr (reinterpret_cast<volatile char*>(addr))
{
  // consider the addr 0 as invalid
  if (addr)
  {
    log::debug("Physical addr requested") << "addr = " << dsp::hex << (void*)addr;
    _addr = (volatile char*)mem::Paging::
                            kernelAD.mmap(0, addr, 1,
                                          mem::Paging::READ 
                                          | mem::Paging::WRITE);
    log::debug("Virtual addr") << "_addr = " << (void*)_addr;
  }
}

LAPICManager::~LAPICManager()
{
  if (_addr)
    mem::Paging::kernelAD.munmap((void*)_addr);
}

void LAPICManager::sendIPI(u8 cpu_apic_id,
                           enum DestinationShortand destination_shorthand,
                           enum DestinationMode destination_mode,
                           enum DeliveryMode delivery_mode,
                           u8 vector)
{
  u32 high = cpu_apic_id << 24;
  u32 low =  destination_shorthand << 18
             | 1 << 14
             | destination_mode << 11
             | delivery_mode << 8
             | vector;

  /* Wait for Idle to send the ipi */
  log::debug("I am stuck here : ") << "Value = " << dsp::bin << _getReg(LAPIC_ICR_LOW);

  while (_getReg(LAPIC_ICR_LOW) & LAPIC_PENDING_IPI)
    continue;

  _setReg(LAPIC_ICR_HIGH, high);
  _setReg(LAPIC_ICR_LOW, low);
}

void LAPICManager::_setReg(u32 reg, u32 value)
{
  *(volatile u32*)(_addr + reg) = value;
}

u32 LAPICManager::_getReg(u32 reg)
{
  return *(volatile u32*)(_addr + reg);
}

}
