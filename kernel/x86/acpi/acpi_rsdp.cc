/*
 * File: acpi_rsdp.cc 
 * Author: Julien Freche <julien.freche@lse.epita.fr> 
 *
 * Description: Root System Descriptor Pointer
 *
 */

#include <cstring.hh>
#include <x86/bios.hh>

#include <x86/acpi_rsdp.hh>

namespace acpi
{

RSDPManager rsdp;

void RSDPManager::init()
{
  /*
   * According to spec, search in:
   * 1/ the first 1K of the ebda
   * 2/ 0xe0000 -> 0xfffff
   */

  size_t ebda_addr = bios::getEBDAPhysAddr();

  if (ebda_addr)
  {
    // FIXME: use virtual addr
    _rsdp_ptr = _searchRSDTinZone(ebda_addr, 0x400);
    if (_rsdp_ptr)
      return;
  }

  // FIXME: use virtual addr
  _rsdp_ptr = _searchRSDTinZone(0xe0000, 0x20000);
}

struct Rsdp* RSDPManager::_searchRSDTinZone(size_t addr, size_t len)
{
  char* addr_ptr = (char*)addr;

  for ( ; len; len--, addr_ptr++)
  {
    if (addr_ptr[0] == ACPI_RSDP_SIGN_STR[0])
    {
      if (strncmp(addr_ptr, ACPI_RSDP_SIGN_STR, ACPI_RSDP_SIGN_STR_LEN ) == 0)
        return (struct Rsdp*)addr_ptr;
    }
  }
  return 0;
}
}
