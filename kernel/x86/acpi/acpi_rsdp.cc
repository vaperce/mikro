/*
 * File: acpi_rsdp.cc
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: Root System Descriptor Pointer
 *
 */

#include <cstring.hh>
#include <arch/bios.hh>

#include <arch/acpi_rsdp.hh>
#include <arch/acpi_common.hh>

namespace acpi
{

RSDPManager rsdp;

bool RSDPManager::init()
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
    _rsdp_ptr = _searchRSDPinZone(ebda_addr, 0x400);
    if (_rsdp_ptr && _checksum_acpi1())
      return true;
  }

  // FIXME: use virtual addr
  _rsdp_ptr = _searchRSDPinZone(0xe0000, 0x20000);
  if (_rsdp_ptr && _checksum_acpi1())
    return true;

  return false;
}

bool RSDPManager::_checksum_acpi1()
{
  return (acpi::checksum(_rsdp_ptr, 20) == 0);
}

struct Rsdp* RSDPManager::_searchRSDPinZone(size_t addr, size_t len)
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
