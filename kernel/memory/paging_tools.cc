/**
 * \file paging_tools.cc
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief Paging internal tools
 */

#include "memory/paging_internal.hh"
#include "memory/paging_macro.hh"
#include "memory/paging_tools.hh"

namespace mem
{

void *PagingTools::bestArea(multiboot_info_t *info, unsigned long after,
    size_t size)
{
  multiboot_memory_map_t *map_entry =
    (multiboot_memory_map_t *) info->mmap_addr;
  u32 nr_entries = info->mmap_length / sizeof (struct multiboot_mmap_entry);

  if (!nr_entries || !(info->flags & MULTIBOOT_INFO_MEM_MAP))
    return 0;

  for (unsigned int i = 0; i < nr_entries; i++)
  {
    if (map_entry->type == MULTIBOOT_MEMORY_AVAILABLE)
    {
      if (map_entry->addr >= after && map_entry->len >= size)
        return (void *) map_entry->addr;

      if (map_entry->addr < after &&
          map_entry->addr + map_entry->len > after &&
          map_entry->len >= (after - map_entry->addr) + size)
        return (void *) after;
    }

    map_entry++;
  }

  return 0;
}

void PagingTools::setUp(List<PMemArea *> *pmas)
{
  for (List<PMemArea *>::Iterator it = pmas->begin(); it != pmas->end(); ++it)
    (*it)->up();
}

}
