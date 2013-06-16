/*
 * File: smp_info.cc
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: Deliver informations on a SMP system
 *
 */

#include <arch/acpi.hh>

#include <arch/smp_info.hh>

namespace smp
{

SMPInfo* info = 0;

bool SMPInfo::init()
{
  if (acpi::manager.madt)
  {
    info = acpi::manager.madt;
    return true;
  }

  // FIXME: Use MP table instead

  return false;
}

}
