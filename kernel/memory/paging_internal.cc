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

PMemArea *PMemArea::halfSplit()
{
  Assert::True(_order == -1);
  size_t newNrPages = nrPages() >> 1;

  _order = _order >> 1;
  _paddr_end = (void *) ((size_t) _paddr_begin + (newNrPages << 12) - 1);

  return new PMemArea((void *) ((size_t) _paddr_begin + (newNrPages << 12)),
      newNrPages, _order);
}

bool KernelReserve::init(void *begin_vaddr, size_t nrPages)
{
  void *vaddr = begin_vaddr;
  for (u32 i = 0; i < nrPages; i++)
  {
    ReservedPage *reserved = new(CRITICAL) ReservedPage(vaddr);

    if (!reserved)
      return false;

    // TODO: use lock free list
    // Well, as it is init, in this case we don't really care here
    reserved->next = _reserve;
    _reserve = reserved;

    _nrReserved++; // Must be atomic or in spin lock

    vaddr = (void *) ((size_t) vaddr + 0x1000);
  }

  return true;
}

bool KernelReserve::check()
{
  // TODO: handle low mem issue
  long reserveStatus = status();
  void *vaddr;
  void *paddr;
  ReservedPage *reserved;

  if (reserveStatus > 0)
  {
    for (long i = 0; i < reserveStatus; i++)
    {
      if (!_pi->kmap(&paddr, &vaddr))
        return false; // Low Mem issue

      reserved = new(CRITICAL) ReservedPage(vaddr);

      if (!reserved)
        return false; // Low Mem issue

      // TODO: use lock free list
      reserved->next = _reserve;
      _reserve = reserved;

      _nrReserved++; // Must be atomic or in spin lock
    }
  }

  return true;
}

bool KernelReserve::onUnmapKernel(VMemArea &vma)
{
  // TODO
  (void) vma;

  return true;
}

bool KernelReserve::onUnmapUser(VMemArea &vma)
{
  // TODO
  (void)vma;

  return true;
}

void *KernelReserve::get()
{
  // TODO: trigger low mem case
  if (!_nrReserved)
    return 0;

  ReservedPage *reserved;
  void *res;

  // TODO: use lock free list
  reserved = _reserve;
  _reserve = reserved->next;
  _nrReserved--; // Must be atomic or in spin lock

  res = reserved->vaddr;
  delete reserved;

  return res;
}

int PMemArea::computeOrder(size_t nrPage)
{
  if (nrPage > bucketSize[MAXBUCKET - 1])
    return -1;

  for (int i = MAXBUCKET - 1; i > 0; i--)
  {
    if (nrPage > bucketSize[i - 1] && nrPage <= bucketSize[i])
      return i;
  }

  return 0;
}

bool StdAllocator::init(unsigned long start, size_t nrPages,
    size_t nrPageRealStart, Set<PMemArea> &toSet)
{
  _startAddr = start;
  _nrPages = nrPages;
  _allocPages = nrPageRealStart;
  _freePages = nrPages - nrPageRealStart;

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

    for (int order = MAXBUCKET - 1; order >= 0; --order)
    {
      while (mapNrPages >= bucketSize[order])
      {
        tmpPMA = new PMemArea((void *) mapStart, bucketSize[order], order);
        if (!tmpPMA)
          return false;

        Pair<Map<unsigned long, PMemArea*>::Iterator, bool> ins_res =
          _buckets[order].pmas.insert(make_pair(mapStart, tmpPMA));
        if (ins_res.first == _buckets[order].pmas.end())
          return false;

        mapNrPages -= bucketSize[order];
        mapStart += (bucketSize[order] << 12);
      }

      if (!mapNrPages)
        break;
    }
  }

  return true;
}

PMemArea *StdAllocator::allocate(int order)
{
  // TODO: do something better to be ok when no mem
  PMemArea *res = 0;
  Map<unsigned long, PMemArea *>::Iterator it;

  // spin[order] lock
  if (!_buckets[order].pmas.empty())
  {
    it = _buckets[order].pmas.begin();
    res = (*it).second;
    _buckets[order].pmas.erase(it);

    // spin[order] unlock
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
          res = (*it).second;
          splited = res->halfSplit();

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
          splited1 = (*it).second;
          splited2 = splited1->halfSplit();

          _buckets[curOrder].pmas.erase(it);

          curOrder--;
          Pair<Map<unsigned long, PMemArea *>::Iterator, bool> ins_res1 =
            _buckets[curOrder].pmas.insert(
                make_pair((unsigned long) splited1->begin(), splited1));

          if (ins_res1.first == _buckets[curOrder].pmas.end())
          {
            delete splited1;
            delete splited2;
            break;
          }

          Pair<Map<unsigned long, PMemArea *>::Iterator, bool> ins_res2 =
            _buckets[curOrder].pmas.insert(
                make_pair((unsigned long) splited2->begin(), splited2));

          if (ins_res2.first == _buckets[curOrder].pmas.end())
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
  }

  if (res)
  {
    _allocPages += bucketSize[order]; // TODO: must be atomic
    _freePages -= bucketSize[order]; // TODO: must be atomic
  }
  return res;
}

bool StdAllocator::deallocate(PMemArea *pma)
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
  {
    _allocPages -= bucketSize[order]; // TODO: must be atomic
    _freePages += bucketSize[order]; // TODO: must be atomic
  }

  return res;
}

bool ReservedAllocator::init(Set<PMemArea> &reserved)
{
  _pmas = new PMemAreaBitField[reserved.size()];
  _nrPmas = reserved.size();

  unsigned int i = 0;
  for (Set<PMemArea>::Iterator it = reserved.begin(); it != reserved.end();
      ++it, ++i)
    if (!_pmas[i].init((*it).begin(), (*it).nrPages()))
      return false;

  return true;
}

PMemArea *ReservedAllocator::allocate(void *paddr, size_t nrPages)
{
  for (unsigned int i = 0; i < _nrPmas; ++i)
  {
    if (_pmas[i].begin() >= paddr &&
        _pmas[i].end() >= (void *) ((unsigned long) paddr +
          ((nrPages - 1) << 12) + 0xFFF))
    {
      // spin lock
      unsigned long max = (unsigned long) paddr -
          (unsigned long) _pmas[i].begin() + nrPages;

      for (unsigned long off = (unsigned long) paddr -
          (unsigned long) _pmas[i].begin(); off < max; ++off)
        if (_pmas[i].test(off))
          return 0;

      for (unsigned long off = (unsigned long) paddr -
          (unsigned long) _pmas[i].begin(); off < max; ++off)
        _pmas[i].set(off);
      // spin unlock

      PMemArea *pma = new PMemArea(paddr, nrPages);
      return pma;
    }
  }

  return 0;
}

bool ReservedAllocator::deallocate(PMemArea *pma)
{
  for (unsigned int i = 0; i < _nrPmas; ++i)
  {
    if (_pmas[i].begin() >= pma->begin() && _pmas[i].end() <= pma->end())
    {
      // spin lock
      unsigned long max = (unsigned long) pma->begin() -
          (unsigned long) _pmas[i].begin() + pma->nrPages();

      for (unsigned long off = (unsigned long) pma->begin() -
          (unsigned long) _pmas[i].begin(); off < max; ++off)
        if (!_pmas[i].test(off))
          return false;

      for (unsigned long off = (unsigned long) pma->begin() -
          (unsigned long) _pmas[i].begin(); off < max; ++off)
        _pmas[i].unset(off);
      // spin unlock

      return true;
    }
  }

  return false;
}

bool ReservedAllocator::PMemAreaBitField::init(void *begin, size_t nrPages)
{
  _begin = begin;
  _nrPages = nrPages;

  unsigned long bfSize;
  if (nrPages & 0xFF)
    bfSize = (nrPages >> 8) + 1;
  else
    bfSize = (nrPages >> 8);

  _bitField = new char[bfSize];

  if (!_bitField)
    return false;

  for (unsigned long i = 0; i < bfSize; ++i)
    _bitField[i] = 0x0;

  return true;
}

PagingInternal::PagingInternal(const unsigned long kADBegin,
    const unsigned long kADEnd, const unsigned long uADBegin,
    const unsigned long uADEnd, const unsigned long dmaEnd)
  : kernelReserve(this), kernelVMAS(CRITICAL), _kernelADBegin(kADBegin),
    _kernelADEnd(kADEnd), _userADBegin(uADBegin), _userADEnd(uADEnd),
    _dmaEnd(dmaEnd)
{ }

PagingInternal::~PagingInternal()
{ }

List<PMemArea *> *PagingInternal::getFreePMAS(size_t nrPages, u16 flags)
{
#ifdef MIKRO_ZONE_DMA
  if (!(flags & ZONE_NORMAL) && !(flags & ZONE_DMA))
#endif /* MIKRO_ZONE_DMA */
    flags |= ZONE_NORMAL;

  PMemArea *pma;
  List<PMemArea *> *res = new(CRITICAL) List<PMemArea*>(CRITICAL);

  if (!res)
    return 0;

  while (nrPages > bucketSize[MAXBUCKET - 1])
  {
    pma = getFreePMA(MAXBUCKET - 1, flags);
    if (!pma)
    {
      delete res;
      return 0;
    }

    if (!res->push_front(pma))
    {
      delete res;
      return 0;
    }

    nrPages -= bucketSize[MAXBUCKET - 1];
  }

  if (nrPages)
  {
    pma = getFreePMA(PMemArea::computeOrder(nrPages), flags);
    if (!pma)
    {
      delete res;
      return 0;
    }

    if (!res->push_front(pma))
    {
      delete res;
      return 0;
    }
  }

  return res;
}

PMemArea *PagingInternal::getFreePMA(int order, u16 flags)
{
  PMemArea *res = 0;

  if (flags & ZONE_NORMAL &&
      _physAllocator._zoneNormal.nrFreePages() >= bucketSize[order])
    res = _physAllocator._zoneNormal.allocate(order);
#ifdef MIKRO_ZONE_DMA
  else if (_physAllocator._zoneDMA.nrFreePages() >= bucketSize[order])
    res = _physAllocator._zoneDMA.allocate(order);
#endif /* MIKRO_ZONE_DMA */

  return res;
}

bool PagingInternal::setFreePMAS(List<PMemArea *> *pmas)
{
  Assert::True(!pmas);

  for (List<PMemArea *>::Iterator it = pmas->begin(); it != pmas->end(); ++it)
    if (!setFreePMA(*it))
      return false;

  return true;
}

bool PagingInternal::setFreePMA(PMemArea *pma)
{
  Assert::True(!pma);

  pma->down();
  if (pma->isFree())
  {
#ifdef MIKRO_ZONE_DMA
    if ((unsigned long) pma->begin() < _dmaEnd &&
        !_physAllocator._zoneDMA.deallocate(pma))
      return false;
    else
#endif /* MIKRO_ZONE_DMA */
    if (!_physAllocator._zoneNormal.deallocate(pma))
      return false;
  }

  return true;
}

void PagingInternal::clearPage(void *page)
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

void *PagingInternal::temporaryMap(void *paddr)
{
  // spin kernelVMAS lock
  void *vaddr = findInAD(kernelVMAS, 1, true);
  if (!vaddr)
  {
    // spin kernelVMAS unlock
    return 0;
  }

  pageTablesKernel_add(paddr, vaddr, 1, READ | WRITE);
  return vaddr;
}

void PagingInternal::temporaryUnmap(void *vaddr)
{
  pageTablesKernel_free(vaddr, 1);
  // spin kernelVMAS unlock
}

bool PagingInternal::reservedMemory(multiboot_info_t *info,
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

/* FIXME: not used any more maybe used later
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
*/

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
        out.insert(PMemArea((void *) ((unsigned long) (*it).end() + 1),
              (void *) max));

      if (ins_res.first == out.end())
        return false;
    }
  }

  return true;
}

bool PagingInternal::addStartKernelMapping(const PMemArea &pma,
    char flags, Set<PMemArea> &startMapping, unsigned long vaddr)
{
  Pair<Set<PMemArea>::Iterator, bool> ins_res2 = startMapping.insert(pma);

  if (ins_res2.first == startMapping.end())
    return false;

  List<PMemArea *> *pmas = 0;
  if (flags & FREEABLE)
  {
    pmas = new List<PMemArea *>(CRITICAL);
    if (!pmas)
      return false;

    size_t mapNrPages = pma.nrPages();
    unsigned long mapStart = (unsigned long) pma.begin();
    PMemArea *tmpPMA;

    if (flags & ONEPAGE)
    {
      for (size_t i = 0; i < mapNrPages; i++)
      {
        tmpPMA = new PMemArea((void *) mapStart, 1);
        if (!tmpPMA)
          return false;

        if (!pmas->push_back(tmpPMA))
          return false;

        mapStart += 0x1000;
      }
    }
    else
    {
      // TODO: use other algorithm like in ZoneAllocator::allocate
      for (int i = MAXBUCKET - 1; i >= 0; i--)
      {
        while (mapNrPages >= bucketSize[i])
        {
          tmpPMA = new PMemArea((void *) mapStart, bucketSize[i]);
          if (!tmpPMA)
            return false;

          if (!pmas->push_back(tmpPMA))
            return false;

          mapNrPages -= bucketSize[i];
          mapStart += (bucketSize[i] << 12);
        }

        if (!mapNrPages)
          break;
      }
    }
  }

  if (!vaddr)
    vaddr = (unsigned long) pma.begin() + _kernelADBegin;

  Pair<Set<VMemArea>::Iterator, bool> ins_res =
    kernelVMAS.insert(VMemArea(pmas, (void *) vaddr, pma.nrPages()));

  if (ins_res.first == kernelVMAS.end())
    return false;

  return true;
}

void *PagingInternal::bestArea(multiboot_info_t *info, unsigned long after,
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

bool PagingInternal::fitInAD(Set<VMemArea> &vmas, unsigned long addr,
    size_t nrPages, bool kernel)
{
  unsigned long beginAddr;
  unsigned long endAddr;

  if (kernel)
  {
    beginAddr = _kernelADBegin;
    endAddr = _kernelADEnd;
  }
  else
  {
    beginAddr = _userADBegin;
    endAddr = _userADEnd;
  }

  Set<VMemArea>::Iterator itNext = vmas.begin();
  ++itNext;

  for (Set<VMemArea>::Iterator it = vmas.begin(); it != vmas.end(); ++it,
      ++itNext)
  {
    if (it == vmas.begin() && (unsigned long) (*it).begin() != beginAddr)
    {
      if (addr >= beginAddr &&
          addr + (nrPages << 12) <= (unsigned long) (*itNext).begin())
        return true;
    }

    if (itNext != vmas.end())
    {
      if ((unsigned long) (*it).end() + 1 != (unsigned long) (*itNext).begin())
      {
        if (addr > (unsigned long) (*it).end() &&
            addr + (nrPages << 12) <= (unsigned long) (*itNext).begin())
          return true;
      }
    }
    else if ((unsigned long) (*it).end() != endAddr)
    {
      if (addr > (unsigned long) (*it).end() &&
          (addr - 1) + (nrPages << 12) <= endAddr)
        return true;
    }
  }

  return false;
}

void *PagingInternal::findInAD(Set<VMemArea> &vmas, size_t nrPages,
    bool kernel)
{
  unsigned long beginAddr;
  unsigned long endAddr;

  if (kernel)
  {
    beginAddr = _kernelADBegin;
    endAddr = _kernelADEnd;
  }
  else
  {
    beginAddr = _userADBegin;
    endAddr = _userADEnd;
  }

  Set<VMemArea>::Iterator itNext = vmas.begin();
  ++itNext;

  for (Set<VMemArea>::Iterator it = vmas.begin(); it != vmas.end(); ++it,
      ++itNext)
  {
    if (it == vmas.begin() && (unsigned long) (*it).begin() != beginAddr)
    {
      if (((unsigned long) (*it).begin() - beginAddr) >> 12 >= nrPages)
        return (void *) beginAddr;
    }

    if (itNext != vmas.end())
    {
      if ((unsigned long) (*it).end() + 1 != (unsigned long) (*itNext).begin())
      {
        if (((unsigned long) (*itNext).begin() - (unsigned long) (*it).end()
              - 1) >> 12 >= nrPages)
          return (void *) ((unsigned long) (*it).end() + 1);
      }
    }
    else if ((unsigned long) (*it).end() != endAddr)
    {
      if ((endAddr - (unsigned long) (*it).end()) >> 12 >= nrPages)
        return (void *) ((unsigned long) (*it).end() + 1);
    }
  }

  return 0;
}

void PagingInternal::setUp(List<PMemArea *> *pmas)
{
  for (List<PMemArea *>::Iterator it = pmas->begin(); it != pmas->end(); ++it)
    (*it)->up();
}

bool PagingInternal::kmap(void **paddr, void **vaddr, bool temporary)
{
  PMemArea *pma = getFreePMA(0, ZONE_NORMAL);
  List<PMemArea*> *pmas;

  if (!pma)
    return false;

  *paddr = pma->begin();

  if (!temporary)
  {
    pmas = new(CRITICAL) List<PMemArea*>(CRITICAL);

    if (!pmas)
      return false;

    if (!pmas->push_front(pma))
      return false;

    pma->up();
  }

  // spin kernelVMAS lock
  *vaddr = findInAD(kernelVMAS, 1, true);
  if (!*vaddr)
  {
    // TODO: free PMAs
    // spin kernelVMAS lock
    return false;
  }

  pageTablesKernel_add(*paddr, *vaddr, 1, READ | WRITE);

  if (!temporary)
  {
    Pair<Set<VMemArea>::Iterator, bool> ins_res =
      kernelVMAS.insert(VMemArea(pmas, *vaddr, 1));

    if (ins_res.first == kernelVMAS.end())
    {
      // TODO: free PMAs
      // spin kernelVMAS unlock
      return false;
    }
    // spin kernelVMAS unlock
  }
  else
    delete pma;

  return true;
}

bool PagingInternal::kunmap(void *vaddr)
{
  if (!vaddr)
    return true;

  // spin lock
  Set<VMemArea>::Iterator it = kernelVMAS.find(VMemArea(0, vaddr, 0x1000));

  if (it == kernelVMAS.end() || !(*it).getPMAS())
    return false;

  PMemArea *pma = *(*it).getPMAS()->begin();
  pageTablesKernel_free(pma->begin(), pma->nrPages());

  if ((*it).getFlag(VMemArea::ZONE_RESERVED)) // FIXME: assert??
    return false;

  if (!setFreePMA(pma))
      return false;

  kernelVMAS.erase(it);
  // spin unlock
  return true;
}

}
