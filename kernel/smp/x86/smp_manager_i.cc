/*
 * File: smp_manager_i.cc 
 * Author: Julien Freche <julien.freche@lse.epita.fr> 
 *
 * Description: Handle SMP on x86 arch
 *
 */

#include <logger.hh>
#include <x86/trampoline.hh>

#include <x86/smp_manager_i.hh>

extern "C" char trampoline_start[];
extern "C" char trampoline_end[];

namespace smp
{

SMPManagerX86 manager_x86;
SMPManager* manager = &manager_x86;

SMPManagerX86::SMPManagerX86()
  : mp_manager(),
    lapic_manager(0)
{
}

void SMPManagerX86::init()
{
  log::info("SMP") << "init";

  if (! mp_manager.init())
    log::err("SMP") << "SMP init fail, continue in mono-processor mode";
  else
    log::info("SMP") << mp_manager.getCpuCount() << " CPU(s) found";

  // FIXME: Change the addr of the lapic manager to the virtual addr
  lapic_manager = LAPICManager((void*)mp_manager.getLocalApicAddr());

  // Time to perform some IOAPIC and LAPIC init
  
  // Wake all APs
  _wakeAllAPs();
}

void SMPManagerX86::_wakeAllAPs()
{
  /* Do not count the actual processor (BSP) */
  u32 ap_count = mp_manager.getCpuCount() - 1;

  // Prepare the trampoline
  memcpy((void*)(TR_START_AP_ADDR),
         trampoline_start,
         trampoline_end - trampoline_start);

  return;

  for (u32 i = 0; i < ap_count; i++)
    _wakeAP(mp_manager.getAPApicID(i));
}

void SMPManagerX86::_wakeAP(u32 local_apic_id)
{
  log::debug("SMP") << "Wake AP : " << local_apic_id;

  // INIT-SIPI-SIPI sequence
  lapic_manager.sendIPI(local_apic_id, LAPICManager::NoShorthand,
                        LAPICManager::Physical, LAPICManager::INIT, 0x0);
  lapic_manager.sendIPI(local_apic_id, LAPICManager::NoShorthand,
                        LAPICManager::Physical, LAPICManager::StartUP,
                        TR_START_AP_VECTOR);
  lapic_manager.sendIPI(local_apic_id, LAPICManager::NoShorthand,
                        LAPICManager::Physical, LAPICManager::StartUP,
                        TR_START_AP_VECTOR);
}

}
