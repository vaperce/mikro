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

bool PagingTools::reservedMemory(multiboot_info_t *info,
    Set<PMemArea> &reserved, unsigned long &max)
{
  multiboot_memory_map_t *map_entry =
    (multiboot_memory_map_t *) info->mmap_addr;
  u32 nr_entries = info->mmap_length / sizeof (struct multiboot_mmap_entry);

  max = 0;
  unsigned long maxAddr;
  size_t nrPages;
  void *startAddr;
  Set<PMemArea> free;

  if (!nr_entries || !(info->flags & MULTIBOOT_INFO_MEM_MAP))
    return false;

  for (unsigned int i = 0; i < nr_entries; i++)
  {
    if (map_entry->type == MULTIBOOT_MEMORY_AVAILABLE)
    {
      startAddr = (void *) (map_entry->addr & ~0xFFF);
      nrPages = map_entry->len >> 12;

      Pair<Set<PMemArea>::Iterator, bool> ins_res =
        free.insert(PMemArea(startAddr, nrPages));

      if (ins_res.first == reserved.end())
        return false;

      maxAddr = (unsigned long) startAddr + (map_entry->len & ~0xFFF) - 1;
      if (maxAddr > max)
        max = maxAddr;
    }

    map_entry++;
  }

  if (!reverseSet(free, reserved, 0xFFFFFFFF))
    return false;

  return true;
}

bool PagingTools::reverseSet(Set<PMemArea> &in, Set<PMemArea> &out,
    unsigned long max)
{
  Set<PMemArea>::Iterator itNext = in.begin();
  ++itNext;

  for (Set<PMemArea>::Iterator it = in.begin(); it != in.end(); ++it, ++itNext)
  {
    if ((unsigned long) (*it).begin() > max)
        break;

    if (it == in.begin() && (*it).begin() != (void *) 0x0)
    {
      Pair<Set<PMemArea>::Iterator, bool> ins_res = out.insert(PMemArea(0,
              (void *) ((unsigned long) (*it).begin() - 1)));

      if (ins_res.first == out.end())
        return false;
    }

    if (itNext != in.end() && (unsigned long) (*itNext).begin() < max)
    {
      if ((unsigned long) (*it).end() + 1 != (unsigned long) (*itNext).begin())
      {
        Pair<Set<PMemArea>::Iterator, bool> ins_res =
          out.insert(PMemArea((void *) ((unsigned long) (*it).end() + 1),
                (void *) ((unsigned long) (*itNext).begin() - 1)));

        if (ins_res.first == out.end())
          return false;
      }
    }
    else if ((*it).end() != (void *) max)
    {
      Pair<Set<PMemArea>::Iterator, bool> ins_res =
        out.insert(PMemArea((void *) ((unsigned long) (*it).end() + 1),
              (void *) max));

      if (ins_res.first == out.end())
        return false;
    }
  }

  return true;
}

bool PagingTools::addStartKernelMapping(const PMemArea &pma,
    bool freeable, Set<PMemArea> &startMapping, unsigned long vaddr)
{
  Pair<Set<PMemArea>::Iterator, bool> ins_res2 = startMapping.insert(pma);

  if (ins_res2.first == startMapping.end())
    return false;

  List<PMemArea *> *pmas = 0;
  if (freeable)
  {
    pmas = new List<PMemArea *>(CRITICAL);
    if (!pmas)
      return false;

    size_t mapNrPages = pma.nrPages();
    unsigned long mapStart = (unsigned long) pma.begin();
    PMemArea *tmpPMA;

    // TODO: use other algorithm like in ZoneAllocator::allocate
    for (int i = MAXBUCKET - 1; i >= 0; i--)
    {
      while (mapNrPages >= StdAllocator::bucketSize[i])
      {
        tmpPMA = new PMemArea((void *) mapStart, StdAllocator::bucketSize[i]);
        if (!tmpPMA)
          return false;

        if (!pmas->push_back(tmpPMA))
          return false;

        mapNrPages -= StdAllocator::bucketSize[i];
        mapStart += (StdAllocator::bucketSize[i] << 12);
      }

      if (!mapNrPages)
        break;
    }
  }

  if (!vaddr)
    vaddr = (unsigned long) pma.begin() + KERNEL_AS_BEGIN;

  Pair<Set<VMemArea>::Iterator, bool> ins_res =
    pi.kASInternal.kernelVMAS.insert(VMemArea(pmas, (void *) vaddr,
          pma.nrPages()));

  if (ins_res.first == pi.kASInternal.kernelVMAS.end())
    return false;

  return true;
}

bool PagingTools::addStartKernelMappingOnePage(const PMemArea &pma,
    Set<PMemArea> &startMapping, unsigned long vaddr)
{
  Pair<Set<PMemArea>::Iterator, bool> ins_res2 = startMapping.insert(pma);

  if (ins_res2.first == startMapping.end())
    return false;

  size_t mapNrPages = pma.nrPages();
  unsigned long mapStart = (unsigned long) pma.begin();
  List<PMemArea *> *pmas = 0;
  PMemArea *tmpPMA;

  for (size_t i = 0; i < mapNrPages; i++)
  {
    pmas = new List<PMemArea *>(CRITICAL);
    if (!pmas)
      return false;

    tmpPMA = new PMemArea((void *) mapStart, 1);
    if (!tmpPMA)
      return false;

    if (!pmas->push_back(tmpPMA))
      return false;

    Pair<Set<VMemArea>::Iterator, bool> ins_res =
      pi.kASInternal.kernelVMAS.insert(VMemArea(pmas, (void *) vaddr, 1));

    if (ins_res.first == pi.kASInternal.kernelVMAS.end())
      return false;

    mapStart += 0x1000;
    vaddr += 0x1000;
  }

  return true;
}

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

void PagingTools::clearPage(void *page)
{
#ifdef MIKRO64
  u64 *data = (u64 *) page;

  // In compiler, we trust
  for (u32 i = 0; i < 0x200; i++, data++)
    *data = 0;
#else /* MIKRO64 */
  u32 *data = (u32 *) page;

  // In compiler, we trust
  for (u32 i = 0; i < 0x400; i++, data++)
    *data = 0;
#endif /* MIKRO64 */
}

void PagingTools::setUp(List<PMemArea *> *pmas)
{
  for (List<PMemArea *>::Iterator it = pmas->begin(); it != pmas->end(); ++it)
    (*it)->up();
}

}
