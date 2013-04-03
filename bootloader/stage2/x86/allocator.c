/*
 * File: allocator.c
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: Dummy memory allocation for the bootloader
 *
 */

#include "logger.h"
#include "allocator.h"

static void* mem_limit;

int allocator_init(struct e820entry* mem_map, u32 entry_number)
{
  for (u32 i = 0; i < entry_number; i++)
  {
    if (mem_map[i].addr == MEM_UPPER)
    {
      if (mem_map[i].type != E820_FREE)
        return -1;

      mem_limit = (char*)mem_map[i].addr + mem_map[i].len;
      log_display_string("mem_limit = ");
      log_display_number((u32)mem_limit, 16);
      log_display_string("\n");
    }
  }

  mem_limit = (void*)0x400000;
  return 0;
}

void* malloc(size_t sz)
{
      log_display_string("size = ");
      log_display_number(sz, 10);
      log_display_string("\n");
  mem_limit = (char*)mem_limit - (sz + 512);
      log_display_string("return addr = ");
      log_display_number((u32)mem_limit, 16);
      log_display_string("\n");
  return mem_limit;
}

void* malloc_page_aligned(size_t sz)
{
  mem_limit = (char*)mem_limit - sz;
  mem_limit = (void*)(~0xfff & (size_t)mem_limit);
  return mem_limit;
}
