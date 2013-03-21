/*
 * File: acpi_common.cc 
 * Author: Julien Freche <julien.freche@lse.epita.fr> 
 *
 * Description: Common struct and functions for ACPI
 *
 */

#include <cstring.hh>
#include <x86/acpi_rsdt.hh>

#include <x86/acpi_common.hh>

namespace acpi
{

void* findACPITable(RSDTManager* rsdt, const char* sign)
{
  int entries = rsdt->getEntryNumber();

  for (int i = 0; i < entries; i++)
  {
    struct ACPIHeader* h = reinterpret_cast<struct ACPIHeader*>(rsdt->getPointerToEntry(i));

    if (!strncmp(h->sig, sign, ACPI_TABLE_SIGN_STR_LEN))
      return (void*)h;
  }

  return 0;
}

}
