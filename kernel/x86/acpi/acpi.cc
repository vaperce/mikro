/*
 * File: acpi.c 
 * Author: Julien Freche <julien.freche@lse.epita.fr> 
 *
 * Description: ACPI operations
 *
 */

#include <x86/acpi.hh>

namespace acpi
{

ACPIManager manager;

void ACPIManager::init()
{
  rsdp = new RSDPManager();
  rsdp->init();

  rsdt = new RSDTManager();
  rsdt->init(rsdp->getRSDTAddr());

  madt = new MADTManager();
  madt->init(rsdt);
  madt->parseCPUs();
}

void ACPIManager::release()
{
  delete madt;
  delete rsdt;
  delete rsdp;
}

}
