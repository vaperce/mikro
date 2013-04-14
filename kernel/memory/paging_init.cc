/**
 * \file paging_init.cc
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief Paging initialization class
 */

#include "paging.hh"
#include "memory/paging_init.hh"

namespace mem
{

PagingInit::PagingInit(Maping *mappings, u32 nrMappings)
  : _maxAddr(0), _mappings(mappings), _nrMappings(nrMappings)
{
  _startAllocator = 0;
  _kernelReserve = 0;

  for (u32 i = 0; i < _nrMappings; i++)
  {
    if (_mappings[i].flags & Mapping::START_ALLOCATOR)
      _startAllocator = _mapping[i];

    if (_mappings[i].flags & Mapping::KERNEL_RESERVE)
      _kernelReserve = _mapping[i];

    if (_startAllocator && _kernelReserve)
      break;
  }
}

bool PagingInit::initStartAllocator()
{
  if (!_startAllocator || _kernelReserve)
    return false;

  kAllocator.startParameter(_startAllocator.paddr,
      _startAllocator.paddr + (_startAllocator.nrPages << 12));
  kAllocator.init();

  return true;
}

bool PagingInit::setReserved(multiboot_info_t *info, size_t maxPhysical)
{
  multiboot_memory_map_t *map_entry =
    (multiboot_memory_map_t *) info->mmap_addr;
  u32 nr_entries = info->mmap_length / sizeof (struct multiboot_mmap_entry);

  size_t max = 0;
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

      max = (unsigned long) startAddr + (map_entry->len & ~0xFFF) - 1;
      if (max > _maxAddr)
        _maxAddr = max;
    }

    map_entry++;
  }

  if (!reverseSet(free, _finalMapping, maxPhysical))
    return false;

  return true;
}

bool PagingInit::initialMapping()
{
  Pair<Set<PMemArea>::Iterator, bool> ins_res;

  for (u32 i = 0; i < _nrMappings; i++)
  {
    ins_res = _finalMapping.insert(
        PMemArea(_mappings[i].paddr, _mappings[i].nrPages)
        );

    if (ins_res.first == _finalMapping.end())
      return false;
  }

  return true;
}

bool PagingInit::initPhysAllocators(size_t zoneNormalBegin)
{
  Set<PMemArea> allocatableAreas;

  if (!reverseSet(_finalMapping, allocatableAreas, _maxAddr))
    return false;

#ifndef MIKRO_ZONE_DMA
  if (pi.physAllocator.iniZoneDMA(0x0, (zoneNormalBegin >> 12),
        allocatableAreas, zoneNormalBegin))
    return false;

  if (pi.physAllocator.iniZoneNormal(zoneNormalBegin, (_maxAddr >> 12) + 1,
      allocatableAreas, zoneNormalBegin))
    return false;
#else /* MIKRO_ZONE_DMA */
  (void) zoneNormalBegin;

  if (pi.physAllocator.iniZoneNormal(0x0, (_maxAddr >> 12) + 1,
        allocatableAreas))
    return false;
#endif /* MIKRO_ZONE_DMA */

  List<PMemArea *> *pmas;
  Pair<Set<VMemArea>::Iterator, bool> ins_res;

  for (u32 i = 0; i < _nrMappings; i++)
  {
    if (!(_mappings[i].flags & Mapping::SYS_RESERVED))
    {
      pmas = pi.physAllocator.earlyAllocate(
          _mappings[i].paddr,
          _mappings[i].nrPages,
          mappings[i].flags & Mapping::FREEABLE,
          mappings[i].flags & Mapping::ZONE_DMA
          );

      if (!pmas)
        return false;

      if (mappings[i].flags & Mapping::FREEABLE)
        pmas = 0;

      ins_res = pi.kASInternal.kernelVMAS.insert(
          VMemArea(_mappings[i].vaddr, _mappings[i].nrPages, pmas)
          );

      if (ins_res.first == pi.kASInternal.kernelVMAS.end())
        return false;
    }
  }

  return true;
}

bool PagingInit::finalize()
{
  if (!pi.kReserve.init((void *) _kernelReserve.vaddr, _kernelReserve.nrPages))
    return false;

  u32 nrPageUsed = kAllocator.pagingOK();

  if (!pi.kReserve.init((void *) (_startAllocator.vaddr + (nrPageUsed << 12)),
        _startAllocator.nrPages - nrPageUsed))
    return false;

  return true;
}

bool PagingInit::reverseSet(Set<PMemArea> &in, Set<PMemArea> &out, size_t max)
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

}
