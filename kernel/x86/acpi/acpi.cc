/*
 * File: acpi.c
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: ACPI operations
 *
 */

#include <arch/acpi.hh>
#include <logger.hh>

namespace acpi
{

ACPIManager manager;

ACPIManager::ACPIManager()
  : rsdp(0),
    rsdt(0),
    madt(0)
{
}

bool ACPIManager::init()
{
  rsdp = new RSDPManager();
  if (!rsdp || !rsdp->init())
  {
    log::err("ACPI") << "Unable to find RSDP";
    release();
    return false;
  }

  rsdt = new RSDTManager();
  if (!rsdt || !rsdt->init(rsdp->getRSDTAddr()))
  {
    log::err("ACPI") << "Unable to find RSDT";
    release();
    return false;
  }

  madt = new MADTManager();
  if (!madt || !madt->init(rsdt))
  {
    log::err("ACPI") << "Unable to find MADT";
    release();
    return false;
  }

  madt->parseCPUs();

  return true;
}

void ACPIManager::release()
{
  if (madt)
    delete madt;

  if (rsdt)
    delete rsdt;

  if (rsdp)
    delete rsdp;
}

}
