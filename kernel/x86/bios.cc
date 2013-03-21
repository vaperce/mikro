/*
 * File: bios.cc 
 * Author: Julien Freche <julien.freche@lse.epita.fr> 
 *
 * Description: Functions useful with a bios
 *
 */

#include <x86/bios.hh>

namespace bios
{

size_t getEBDAPhysAddr()
{
  // FIXME: Get virtual addr here, when paging is activated
  u16* ebda_base_addr = (u16*)BDA_EBDA_BASE_ADDR;
  return ebda_base_addr[0] << 4;
}

}
