/*
 * File: multiboot_info.cc
 * Author: Julien Freche <julien.freche@lse.epita.fr> 
 *
 * Description: Dump informations in the multiboot info struct
 *
 */

#include <console.hh>
#include <multiboot.h>

#include <multiboot_info.hh>

void dumpMultibootInfo(struct multiboot_info* info)
{
  mko::kout << "Multiboot info :\n\n";

  if ((info->flags & MULTIBOOT_INFO_MEMORY) > 0)
  {
    mko::kout << mko::hex << "Memory info :\n"
      << "Lower memory available: " << info->mem_lower
      << "\nUpper memory available: " << info->mem_upper
      << "\n" << mko::dec;
  }
}
