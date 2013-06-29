/*
 * File: allocator.c
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: Dummy memory allocation for the bootloader
 *
 */

#include "abort.h"
#include "allocator.h"

static void* mem_limit = 0;

int allocator_init(struct e820entry* mem_map, u32 entry_number)
{
  (void)mem_map;
  (void)entry_number;

  // FIXME: Do something smart ?
#if 0
  for (u32 i = 0; i < entry_number; i++)
  {
    if (mem_map[i].addr == MEM_UPPER)
    {
      if (mem_map[i].type != E820_FREE)
        return -1;

      mem_limit = (char*)mem_map[i].addr + mem_map[i].len;
    }
  }
#endif

  // Use this addr because it is the last mapped by mikro
  mem_limit = (void*)0x400000;
  return 0;
}

void* malloc(size_t sz)
{
  if (!mem_limit)
    abort("Trying to allocate data before allocator init");

  mem_limit = (char*)mem_limit - sz;
  return mem_limit;
}

void* malloc_page_aligned(size_t sz)
{
  if (!mem_limit)
    abort("Trying to allocate data before allocator init");

  mem_limit = (char*)mem_limit - sz;
  mem_limit = (void*)(~0xfff & (size_t)mem_limit);
  return mem_limit;
}

void* get_mem_limit()
{
  return mem_limit;
}
