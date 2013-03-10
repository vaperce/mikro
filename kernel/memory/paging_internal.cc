/**
 * \file paging_internal.cc
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief Paging internal tools
 */

#include <paging.hh>

namespace mem
{

unsigned int bucketSize[] =
{
  1,
  2,
  4,
  8,
  16,
  32,
  64,
  128,
  256,
  512,
  1024
};

bool KernelReserve::add(VMemArea &vma)
{
  ReservedPage* reserved;
  List<PMemArea *> *pmas = vma.getPMAS();
  unsigned long vaddr = (unsigned long) vma.begin();

  for (List<PMemArea *>::Iterator it = pmas->begin(); it != pmas->end(); ++it)
  {
    unsigned long paddr = (unsigned long) (*it)->begin();
    size_t nrPages = (*it)->nrPages();

    for (size_t i = 0; i < nrPages; i++)
    {
      reserved = new ReservedPage((void *) paddr, (void *) vaddr);

      if (!reserved)
        return false;

      // spin lock
      reserved->next = _reserve;
      _reserve = reserved;
      // spin unlock
      _nrReserved++; // Must be atomic or in spin lock

      paddr += 0x1000;
      vaddr += 0x1000;
    }
  }

  return true;
}

bool KernelReserve::add(VMemArea &vma, u32 minus)
{
  ReservedPage* reserved;
  List<PMemArea *> *pmas = vma.getPMAS();
  unsigned long vaddr = (unsigned long) vma.begin();

  for (List<PMemArea *>::Iterator it = pmas->begin(); it != pmas->end(); ++it)
  {
    unsigned long paddr = (unsigned long) (*it)->begin();
    size_t nrPages = (*it)->nrPages();

    for (size_t i = 0; i < nrPages; i++)
    {
      if (!minus)
      {
        reserved = new ReservedPage((void *) paddr, (void *) vaddr);

        if (!reserved)
          return false;

        // spin lock
        reserved->next = _reserve;
        _reserve = reserved;
        // spin unlock
        _nrReserved++; // Must be atomic or in spin lock

        paddr += 0x1000;
        vaddr += 0x1000;
      }
      else
        minus--;
    }
  }

  return true;
}

KernelReserve::ReservedPage *KernelReserve::get()
{
  Assert::True(!_nrReserved);
  ReservedPage *reserved;

  // spin lock
  reserved = _reserve;
  _reserve = reserved->next;
  // spin unlock
  _nrReserved--; // Must be atomic or in spin lock

  return reserved;
}

int PMemArea::computeOrder()
{
  size_t cnrPages = nrPages();

  if (cnrPages > bucketSize[MAXBUCKET - 1])
    return -1;

  for (int i = MAXBUCKET - 1; i > 0; i--)
  {
    if (cnrPages > bucketSize[i - 1] && cnrPages <= bucketSize[i])
      return i;
  }

  return 0;
}

bool ZoneAllocator::init(unsigned long start, size_t nrPages,
    Set<PMemArea> &toSet)
{
  _startAddr = start;
  _nrPages = nrPages;

  unsigned long endZone = start + (nrPages << 12) - 1;

  unsigned long mapStart;
  size_t mapNrPages;

  PMemArea *tmpPMA;

  for (Set<PMemArea>::Iterator it = toSet.begin(); it != toSet.end(); ++it)
  {
    if ((unsigned long) (*it).end() < start ||
        (unsigned long) (*it).begin() > endZone)
      continue;

    if ((unsigned long) (*it).begin() < start)
      mapStart = start;
    else
      mapStart = (unsigned long) (*it).begin();

    if ((unsigned long) (*it).end() > endZone)
      mapNrPages = (endZone - mapStart + 1) >> 12;
    else
      mapNrPages = ((unsigned long) (*it).end() - mapStart + 1) >> 12;

    for (int i = MAXBUCKET - 1; i >= 0; i--)
    {
      while (mapNrPages >= bucketSize[i])
      {
        tmpPMA = new PMemArea((void *) mapStart, mapNrPages);
        if (!tmpPMA)
          return false;

        Pair<Map<unsigned long, PMemArea*>::Iterator, bool> ins_res =
          _buckets[i].pmas.insert(make_pair(mapStart, tmpPMA));
        if (ins_res.first == _buckets[i].pmas.end())
          return false;

        _allocPages += bucketSize[i];
        mapNrPages -= bucketSize[i];
        mapStart += (bucketSize[i] << 12);
      }

      if (!mapNrPages)
        break;
    }
  }

  return true;
}

// Never ask for more than bucketSize[MAXBUCKET - 1]
PMemArea *ZoneAllocator::allocate(size_t nrPages)
{
  Assert::True(nrPages > bucketSize[MAXBUCKET - 1]);
  int order = 0;
  PMemArea *res = 0;
  Map<unsigned long, PMemArea *>::Iterator it;

  for (int i = MAXBUCKET - 1; i > 0; i--)
  {
    if (nrPages > bucketSize[i - 1] && nrPages <= bucketSize[i])
    {
      order = i;
      break;
    }
  }


  // spin[order] lock
  if (!_buckets[order].pmas.empty())
  {
    it = _buckets[order].pmas.begin();
    res = (*it).second;
    _buckets[order].pmas.erase(it);

    // spin[order] unlock
    _allocPages += nrPages;
    return res;
  }
  else
  {
    int curOrder = order + 1;

    // spin[curOrder] lock
    while (true)
    {
      if (!_buckets[curOrder].pmas.empty())
      {
        if (curOrder == order + 1)
        {
          PMemArea *splited;

          it = _buckets[curOrder].pmas.begin();
          split((*it).second, &res, &splited);

          delete (*it).second;
          _buckets[curOrder].pmas.erase(it);

          Pair<Map<unsigned long, PMemArea *>::Iterator, bool> ins_res =
            _buckets[curOrder - 1].pmas.insert(
                make_pair((unsigned long) splited->begin(), splited));

          if (ins_res.first == _buckets[curOrder - 1].pmas.end())
          {
            delete res;
            delete splited;
            res = 0;
          }
          break;
        }
        else
        {
          PMemArea *splited1;
          PMemArea *splited2;

          it = _buckets[curOrder].pmas.begin();
          split((*it).second, &splited1, &splited2);

          delete (*it).second;
          _buckets[curOrder].pmas.erase(it);

          curOrder--;
          Pair<Map<unsigned long, PMemArea *>::Iterator, bool> ins_res1 =
            _buckets[curOrder - 1].pmas.insert(
                make_pair((unsigned long) splited1->begin(), splited1));

          if (ins_res1.first == _buckets[curOrder - 1].pmas.end())
          {
            delete splited1;
            break;
          }

          Pair<Map<unsigned long, PMemArea *>::Iterator, bool> ins_res2 =
            _buckets[curOrder - 1].pmas.insert(
                make_pair((unsigned long) splited2->begin(), splited2));

          if (ins_res2.first == _buckets[curOrder - 1].pmas.end())
          {
            delete splited2;
            break;
          }
        }
      }
      else
      {
        if (curOrder == MAXBUCKET - 1)
          break;

        curOrder++;

        // spin[curOrder] lock
      }
    }

    for (int i = curOrder; i >= order; i--)
      // spin[i] unlock
      ;

    if (res)
      _allocPages += nrPages; // TODO: must be atomic
    return res;
  }
}

bool ZoneAllocator::deallocate(PMemArea *pma)
{
  bool res = false;
  unsigned long buddyAddr;
  int order = pma->order();
  int curOrder = pma->order();
  Map<unsigned long, PMemArea *>::Iterator it;

  // spin[order] lock
  while (true)
  {
    buddyAddr = (unsigned long) pma->begin() ^
        bucketSize[pma->order()];

    it = _buckets[pma->order()].pmas.find(buddyAddr);
    if (it != _buckets[pma->order()].pmas.end())
    {
      if (buddyAddr < (unsigned long) pma->begin())
        *pma = PMemArea((void *) buddyAddr, pma->end(), pma->order() + 1);
      else
        *pma = PMemArea(pma->begin(), (*it).second->end() , pma->order() + 1);

      delete (*it).second;
      _buckets[pma->order()].pmas.erase(it);

      if (curOrder == MAXBUCKET - 1)
        break;

      curOrder++;

      // spin[curOrder] lock
    }
    else
      break;
  }

  Pair<Map<unsigned long, PMemArea *>::Iterator, bool> ins_res =
    _buckets[curOrder].pmas.insert(
        make_pair((unsigned long) pma->begin(), pma));

  res = (ins_res.first != _buckets[curOrder].pmas.end());

  for (int i = curOrder; i >= order; i--)
    // spin[i] unlock
    ;

  if (res)
    _allocPages -= bucketSize[order]; // TODO: must be atomic

  return res;
}

void ZoneAllocator::split(PMemArea *from, PMemArea **to1, PMemArea **to2)
{
  unsigned long mid = (unsigned long) from->begin() +
    ((unsigned long) from->end() - (unsigned long) from->begin() + 1) / 2;

  *to1 = new PMemArea(from->begin(), (void *) (mid - 1), from->order() - 1);
  *to2 = new PMemArea((void *) mid, from->end(), from->order() - 1);
}

PagingInternal::PagingInternal(const unsigned long offset)
  : _kernelOffset(offset)
{ }

PagingInternal::~PagingInternal()
{ }

PMemArea *PagingInternal::getFreePMA(size_t nr_page, char flags)
{
  PMemArea *res = 0;
// #ifdef MIKRO_ZONE_DMA
  if (flags & Paging::ZONE_DMA)
  {
    res = _physAllocator._zoneDMA.allocate(nr_page);
    res->setFlags(Paging::ZONE_DMA);
  }
// #endif /* MIKRO_ZONE_DMA */

  if (flags & Paging::ZONE_KERNEL)
  {
    res = _physAllocator._zoneKernel.allocate(nr_page);
    res->setFlags(Paging::ZONE_KERNEL);
  }

  if (flags & Paging::ZONE_HIGH)
  {
    res = _physAllocator._zoneHigh.allocate(nr_page);
    res->setFlags(Paging::ZONE_HIGH);
  }

  return res;
}

bool PagingInternal::setFreePMA(PMemArea *pma)
{
  Assert::True(!pma);
  Assert::True(!pma->isFree());

// #ifdef MIKRO_ZONE_DMA
  if (pma->getFlag(Paging::ZONE_DMA))
    return _physAllocator._zoneDMA.deallocate(pma);
// #endif /* MIKRO_ZONE_DMA */

  if (pma->getFlag(Paging::ZONE_KERNEL))
    return _physAllocator._zoneKernel.deallocate(pma);

  if (pma->getFlag(Paging::ZONE_HIGH))
    return _physAllocator._zoneHigh.deallocate(pma);

  return false;
}

void PagingInternal::clearPage(void *page)
{
  unsigned long *data = (unsigned long *) page;

  // In compiler, we trust
  for (u32 i = 0; i < 0x1000; i++, data++)
    *data = 0;
}

bool PagingInternal::reservedMemory(multiboot_info_t *info,
    Set<PMemArea> &reserved, unsigned long &max)
{
  multiboot_memory_map_t *map_entry =
    (multiboot_memory_map_t *) info->mmap_addr;
  u32 nr_entries = info->mmap_length / sizeof (struct multiboot_mmap_entry);

  max = 0;
  unsigned long maxAddr;
  unsigned long nrPages;
  void *startAddr;

  if (!nr_entries || !(info->flags & MULTIBOOT_INFO_MEM_MAP))
    return false;

  for (unsigned int i = 0; i < nr_entries; i++)
  {
    startAddr = (void *) (map_entry->addr & ~0xFFF);

    if (map_entry->type != MULTIBOOT_MEMORY_AVAILABLE)
    {
      if (map_entry->len % 0x1000)
        nrPages = (map_entry->len >> 12) + 1; // not page aligned
      else
        nrPages = map_entry->len >> 12; // page aligned

      Pair<Set<PMemArea>::Iterator, bool> ins_res =
        reserved.insert(PMemArea(startAddr, nrPages));

      if (ins_res.first == reserved.end())
        return false;
    }
    else
    {
      maxAddr = (unsigned long) startAddr + (map_entry->len & ~0xFFF) - 1;
      if (maxAddr > max)
        max = maxAddr;
    }

    map_entry++;
  }

  return true;
}

bool PagingInternal::addToSet(Set<PMemArea> &set, const PMemArea &pma)
{
  Set<PMemArea>::Iterator beginIn;
  Set<PMemArea>::Iterator endIn;
  Set<PMemArea>::Iterator beginOverlap;
  Set<PMemArea>::Iterator endOverlap;

  for(Set<PMemArea>::Iterator it = set.begin(); it != set.end(); ++it)
  {
    if (pma.begin() >= (*it).begin() && pma.begin() < (*it).end())
      beginIn = it;

    if (pma.end() >= (*it).begin() && pma.end() < (*it).end())
    {
      endIn = it;

      if (beginIn == endIn)
        return true;

      break;
    }

    if (beginOverlap == set.end())
    {
      if (pma.begin() < (*it).begin() && pma.end() > (*it).end())
        beginOverlap = it;
    }
    else if (!(pma.begin() < (*it).begin() && pma.end() > (*it).end()))
    {
      endOverlap = it;
      --endOverlap;
      break;
    }
  }

  if (beginIn != set.end())
  {
    if (endIn != set.end())
    {
      *beginIn = PMemArea((*beginIn).begin(), (*endIn).end());

      if (beginIn != endIn)
      {
        Set<PMemArea>::Iterator itErase;
        Set<PMemArea>::Iterator itCur;
        for (itErase = beginIn, itCur = ++beginIn; itCur != endIn;
            itErase = itCur, ++itCur)
          set.erase(itErase);
        set.erase(endIn);
      }
    }
    else if (endOverlap != set.end())
    {
      *beginIn = PMemArea((*beginIn).begin(), pma.end());

      Set<PMemArea>::Iterator itErase;
      Set<PMemArea>::Iterator itCur;
      for (itErase = beginIn, itCur = ++beginIn; itCur != endOverlap;
          itErase = itCur, ++itCur)
        set.erase(itErase);
      set.erase(endOverlap);
    }

    return true;
  }

  if (beginOverlap != set.end())
  {
    if (endIn != set.end())
    {
      *beginOverlap = PMemArea(pma.begin(), (*endIn).end());

      Set<PMemArea>::Iterator itErase;
      Set<PMemArea>::Iterator itCur;
      for (itErase = beginOverlap, itCur = ++beginOverlap; itCur != endIn;
          itErase = itCur, ++itCur)
        set.erase(itErase);
      set.erase(endIn);
    }
    else if (endOverlap != set.end())
    {
      *beginOverlap = PMemArea(pma.begin(), pma.end());

      if (beginOverlap != endOverlap)
      {
        Set<PMemArea>::Iterator itErase;
        Set<PMemArea>::Iterator itCur;
        for (itErase = beginOverlap, itCur = ++beginOverlap;
            itCur != endOverlap; itErase = itCur, ++itCur)
          set.erase(itErase);
        set.erase(endOverlap);
      }
    }

    return true;
  }

  Pair<Set<PMemArea>::Iterator, bool> ins_res = set.insert(pma);

  return (ins_res.first != set.end());
}

bool PagingInternal::reverseSet(Set<PMemArea> &in, Set<PMemArea> &out,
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
        out.insert(PMemArea((void *) ((unsigned long) (*it).begin() - 1),
              (void *) max));

      if (ins_res.first == out.end())
        return false;
    }
  }

  return true;
}

VMemArea *PagingInternal::addStartKernelMapping(const PMemArea &pma,
    char rights, bool freeable, Set<PMemArea> &startMapping,
    Set<VMemArea> &kernelVMAS)
{
  if (!addToSet(startMapping, pma))
    return 0;

  List<PMemArea *> *pmas = 0;
  if (freeable)
  {
    pmas = new List<PMemArea *>();
    if (!pmas)
      return 0;

    size_t mapNrPages = pma.nrPages();
    unsigned long mapStart = (unsigned long) pma.begin();
    PMemArea *tmpPMA;

    for (int i = MAXBUCKET - 1; i >= 0; i--)
    {
      while (mapNrPages >= bucketSize[i])
      {
        tmpPMA = new PMemArea((void *) mapStart, mapNrPages);
        if (!tmpPMA)
          return 0;

        if (!pmas->push_back(tmpPMA))
          return 0;

        mapNrPages -= bucketSize[i];
        mapStart += (bucketSize[i] << 12);
      }

      if (!mapNrPages)
        break;
    }
  }

  Pair<Set<VMemArea>::Iterator, bool> ins_res =
    kernelVMAS.insert(VMemArea(pmas, phys2virt(pma.begin()),
            phys2virt(pma.end())));

  if (ins_res.first == kernelVMAS.end())
    return 0;

  (*ins_res.first).setFlags(rights | Paging::ZONE_DMA | Paging::KERNEL);

  return &(*ins_res.first);
}

unsigned long PagingInternal::maxStartAlloc(multiboot_info_t *info,
    unsigned long startAddr)
{
  multiboot_memory_map_t *map_entry =
    (multiboot_memory_map_t *) info->mmap_addr;
  u32 nr_entries = info->mmap_length / sizeof (struct multiboot_mmap_entry);

  if (!nr_entries || !(info->flags & MULTIBOOT_INFO_MEM_MAP))
    return 0;

  unsigned long beginAddr;
  unsigned long endAddr;

  for (unsigned int i = 0; i < nr_entries; i++)
  {
    if (map_entry->type == MULTIBOOT_MEMORY_AVAILABLE)
    {
      beginAddr = map_entry->addr & ~0xFFF;
      endAddr = beginAddr + (map_entry->len & ~0xFFF) - 1;

      if (startAddr >= beginAddr && startAddr < endAddr)
        return endAddr;
    }

    map_entry++;
  }

  return 0;
}

}
