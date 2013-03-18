/*
 * File: smp_manager_i.cc 
 * Author: Julien Freche <julien.freche@lse.epita.fr> 
 *
 * Description: Handle SMP on x86 arch
 *
 */

#include <logger.hh>
#include <paging.hh>
#include <x86/trampoline.hh>

#ifdef MIKRO32
# include <i386/asm.hh>
#endif

#include <x86/smp_manager_i.hh>

extern "C" char trampoline_start[];
extern "C" char trampoline_end[];
extern "C" char trampoline_data_start[];
extern "C" char trampoline_data_end[];

extern "C" u32 trampolineCR3;
extern "C" u32 trampolineStack;

static u32 wakeCPUCount;

extern "C" void startAPKernel()
{
  /* Entry point in kernel for APs */
  wakeCPUCount++;
  log::info("AP") << "Up!";
}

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
  memcpy((void*)(TR_START_AP_ADDR_VIRT),
         trampoline_start,
         trampoline_end - trampoline_start);

  for (u32 i = 0; i < ap_count; i++)
    _wakeAP(mp_manager.getAPApicID(i));

  log::info("AP") << trampolineCR3;
}

void SMPManagerX86::_wakeAP(u32 local_apic_id)
{
  u32 currentCpuCount = wakeCPUCount;

  log::debug("SMP") << "Wake AP : " << local_apic_id;

  // FIXME: Unmap this page later ?
  void* stack = mem::Paging::kernelAD.mmap(0, 1, mem::Paging::ZONE_NORMAL
                                               | mem::Paging::READ
                                               | mem::Paging::WRITE);
  
#ifdef MIKRO32
  trampolineCR3 = AsmI386::get_cr3();
#else
  trampolineCR3 = 0;
#endif

  trampolineStack = (u32)stack;

  // Copy the data to the right place
  memcpy((void*)(TR_START_AP_ADDR_VIRT + (trampoline_data_start - trampoline_start)),
         trampoline_data_start,
         trampoline_data_end - trampoline_data_start);

  // INIT-SIPI-SIPI sequence
  lapic_manager.sendIPI(local_apic_id, LAPICManager::NoShorthand,
                        LAPICManager::Physical, LAPICManager::INIT, 0x0);
  lapic_manager.sendIPI(local_apic_id, LAPICManager::NoShorthand,
                        LAPICManager::Physical, LAPICManager::StartUP,
                        TR_START_AP_VECTOR);
  lapic_manager.sendIPI(local_apic_id, LAPICManager::NoShorthand,
                        LAPICManager::Physical, LAPICManager::StartUP,
                        TR_START_AP_VECTOR);

  /* Wait for the AP */
  while (currentCpuCount == wakeCPUCount)
    continue;
}

}
