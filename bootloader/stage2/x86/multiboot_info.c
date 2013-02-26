/*
 * File: multiboot_info.c
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: Fill the multiboot info struct
 *
 */

#include <types.hh>

#include "abort.h"

#include "multiboot_info.h"

struct multiboot_header* findMultibootHeader(char* file_content)
{
  struct multiboot_header* header = (struct multiboot_header*)file_content;
  u32 tries = MULTIBOOT_SEARCH;

  for (u32 i = 0; i < tries; i++)
  {
    if (header->magic == MULTIBOOT_HEADER_MAGIC)
      if (header->checksum == (- (header->flags + header->magic)))
        return header;
    header = (struct multiboot_header*)++file_content;
  }

  return 0;
}

u8 multibootAlignModule(struct multiboot_header* header)
{
  return ((header->flags & MULTIBOOT_PAGE_ALIGN) > 0);
}

void fillMultibootMemInfo(multiboot_info_t* info,
                          struct e820entry* mmap,
                          u32 entry_number)
{
  info->mmap_addr = (u32)mmap;
  info->mmap_length = entry_number * sizeof (struct e820entry);

  for (u32 i = 0; i < entry_number; i++)
  {
    if (mmap->addr == MEM_LOWER && mmap->type == E820_FREE)
      info->mem_lower = (mmap->len / 1024);
    if (mmap->addr == MEM_UPPER && mmap->type == E820_FREE)
      info->mem_upper = (mmap->len / 1024);
    mmap++;
  }
}

int fillMultibootInfo(struct multiboot_header* header,
                      multiboot_info_t* info,
                      struct e820entry* mmap,
                      u32 entry_number)
{
  info->flags = 0;

  if ((header->flags & MULTIBOOT_MEMORY_INFO) > 0)
  {
    info->flags |= MULTIBOOT_INFO_MEMORY;
    info->flags |= MULTIBOOT_INFO_MEM_MAP;
    fillMultibootMemInfo(info, mmap, entry_number);
  }
  if ((header->flags & MULTIBOOT_VIDEO_MODE) > 0)
    abort("Multiboot video info is not currently supported");
  if ((header->flags & MULTIBOOT_AOUT_KLUDGE) > 0)
    abort("Multiboot aout kludge is not currently supported");

  return 1;
}
