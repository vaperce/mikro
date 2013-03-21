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

void init()
{
  rsdp.init();
  rsdt.init(rsdp.getRSDTAddr());
  //madt.init(&rsdt);
  //madt.parseCPUs();
}

}
