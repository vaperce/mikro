/*
 * File: smp_manager_i.cc 
 * Author: Julien Freche <julien.freche@lse.epita.fr> 
 *
 * Description: Handle SMP on x86 arch
 *
 */

#include <logger.hh>

#include <x86/smp_manager_i.hh>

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
}

}
