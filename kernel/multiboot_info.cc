/*
 * File: multiboot_info.cc
 * Author: Julien Freche <julien.freche@lse.epita.fr> 
 *
 * Description: Dump informations in the multiboot info struct
 *
 */

#include <console.hh>
#include <multiboot.h>
#include <types.hh>

#include <multiboot_info.hh>

void dumpMultibootInfo(struct multiboot_info* info)
{
  mko::kout << "Multiboot info :\n\n";

  if ((info->flags & MULTIBOOT_INFO_MEMORY) > 0)
  {
    mko::kout << mko::hex << "Memory info :\n"
      << "Lower memory available: " << info->mem_lower
      << "\nUpper memory available: " << info->mem_upper
      << "\n\n" << mko::dec;
  }
  if ((info->flags & MULTIBOOT_INFO_MEM_MAP) > 0)
  {
    mko::kout << "Memory Map :\n";

    u32 entries = info->mmap_length / sizeof (struct multiboot_mmap_entry);
    char* mmapc = (char*)info->mmap_addr;
    struct multiboot_mmap_entry* mmap = (struct multiboot_mmap_entry*)(mmapc);

    for (u32 i = 0; i < entries; i++)
    {
      mko::kout << mko::hex <<  i << " : " << (u32)mmap->addr << " -- "
                << (u32)mmap->len << " -- ";
      if (mmap->type == MULTIBOOT_MEMORY_AVAILABLE)
        mko::kout << "Free\n";
      else
        mko::kout << "Reserved\n";
      mmapc += mmap->size + 4; // Add the size of the size field
      mmap = (struct multiboot_mmap_entry*)mmapc;
    }
    mko::kout << mko::dec;

  }
}
