/*
 * File: acpi_rsdt.cc 
 * Author: Julien Freche <julien.freche@lse.epita.fr> 
 *
 * Description: Root System Descriptor Table
 *
 */

#include <x86/acpi_rsdt.hh>

namespace acpi
{

RSDTManager rsdt;

void RSDTManager::init(void* addr)
{
  _rsdt_ptr = reinterpret_cast<struct Rsdt*>(addr);
}

}
