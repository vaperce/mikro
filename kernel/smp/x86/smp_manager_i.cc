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
#include <x86/acpi.hh>

#ifdef MIKRO32
# include <i386/asm.hh>
#endif

#include <x86/smp_manager_i.hh>

extern "C" char trampoline_start[];
extern "C" char trampoline_end[];

extern "C" char trampolineCR3[];
extern "C" char trampolineStack[];
extern "C" char trampolineJmpAddr[];

static u32 wakeCPUCount;

extern "C" void startAPKernel()
{
  /* Entry point in kernel for APs */
  wakeCPUCount++;
  log::info("AP") << "Up!";

  while (1)
    continue;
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

  // FIXME: this call should not be here
  acpi::init();

  if (! mp_manager.init())
    log::err("SMP") << "SMP init fail, continue in mono-processor mode";
  else
    log::info("SMP") << acpi::madt.getCPUCount() << " logical CPU(s) found";

  lapic_manager = LAPICManager((void*)mp_manager.getLocalApicAddr());

  // FIXME: Time to perform some IOAPIC and LAPIC init
  
  if (acpi::madt.getCPUCount())
    _wakeAllAPs();
}

void SMPManagerX86::_wakeAllAPs()
{
  /* Do not count the actual processor (BSP) */
  u32 ap_count = acpi::madt.getCPUCount() - 1;
  wakeCPUCount = 1;

  // Prepare the trampoline
  memcpy((void*)(TR_START_AP_ADDR_VIRT),
         trampoline_start,
         trampoline_end - trampoline_start);

  for (u32 i = 0; i < ap_count; i++)
  {
    u8 apic_id = acpi::madt.getAPICid(i);

    /* Do not wake the current processor */
    if (apic_id == mp_manager.getBSPApicID())
      continue;

    _wakeAP(apic_id);
  }
}

void SMPManagerX86::_wakeAP(u32 local_apic_id)
{
  u32 currentCpuCount = wakeCPUCount;
  u32* trampoline_cr3 = (u32*)(TR_START_AP_ADDR_VIRT + (trampolineCR3 - trampoline_start));
  u32* trampoline_stack = (u32*)(TR_START_AP_ADDR_VIRT + (trampolineStack - trampoline_start));
  u32* trampoline_jmp_addr = (u32*)(TR_START_AP_ADDR_VIRT + (trampolineJmpAddr - trampoline_start));

  log::debug("SMP") << "Wake AP : " << local_apic_id;

  // FIXME: Unmap this page later ?
  void* stack = mem::kernelAD.mmap(0, 1, mem::ZONE_NORMAL | mem::READ | mem::WRITE);
  
#ifdef MIKRO32
  trampoline_cr3[0] = AsmI386::get_cr3();
#else
  trampoline_cr3[0] = 0;
#endif

  // Stack grows downwards, take the end of the page
  trampoline_stack[0] = (u32)((char*)stack + 0x1000);
  trampoline_jmp_addr[0] = (u32)startAPKernel;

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
