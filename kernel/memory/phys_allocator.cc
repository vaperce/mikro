/**
 * \file phys_allocator.cc
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief Page physical allocator
 */

#include "arch/asm.hh"
#include "memory/phys_allocator.hh"
#include "memory/paging_internal.hh"

namespace mem
{

unsigned int StdAllocator::bucketSize[] =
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

AllocItem *StdAllocator::AllocItem::split()
{
  size_t newNrPages = nrPages() >> 1;

  _order--;
  _paddr_end = (void *) ((size_t) _paddr_begin + (newNrPages << 12) - 1);

  return new(CRITICAL) AllocItem((void *) ((size_t) _paddr_begin +
        (newNrPages << 12)), newNrPages, _order, _areaID);
}

AllocItem *StdAllocator::AllocItem::merge()
{
  size_t newNrPages = nrPages() << 1;

  _order++;
  _paddr_end = (void *) ((size_t) _paddr_begin + (newNrPages << 12) - 1);
}

u8 StdAllocator::computeOrder(u32 nrPage)
{
  if (nrPage > StdAllocator::bucketSize[MAXBUCKET - 1])
    return MAXBUCKET;

  for (i8 i = MAXBUCKET - 1; i > 0; i--)
  {
    if (nrPage > StdAllocator::bucketSize[i - 1] &&
        nrPage <= StdAllocator::bucketSize[i])
      return i;
  }

  return MAXBUCKET;
}

bool StdAllocator::init(size_t start, u32 nrPages, u32 realNrPages,
    Set<PMemArea> &allocatableAreas, void *preAlloc)
{
  _startAddr = start;
  _nrPages = nrPages;
  _realNrPages = realNrPages;
  _freePages = _realNrPages - _allocPages;

  size_t endZone = start + (nrPages << 12) - 1;

  size_t mapStart;
  size_t mapNrPages;

  StdAllocItem *allocIt;
  StdAllocItem *itOffset = (StdAllocItem *) preAlloc;

  size_t curArea = 0;

  for (Set<PMemArea>::Iterator it = toSet.begin(); it != toSet.end(); ++it)
  {
    if ((unsigned long) (*it).end() < start ||
        (unsigned long) (*it).begin() > endZone)
      continue;

    curArea++;
  }

  _areas = new Area[curArea];
  curArea = 0;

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

    _area[curArea].begin = mapStart;
    _area[curArea].items = itOffset;
    _area[curArea].maxItems = mapNrPages;
    itOffset += mapNrPages;

    for (int order = MAXBUCKET - 1; order >= 0; --order)
    {
      while (mapNrPages >= StdAllocator::bucketSize[order])
      {
        allocIt = new StdAllocItem((void *) mapStart,
            StdAllocator::bucketSize[order], order, curArea);

        if (!allocIt)
          return false;

        if (!_buckets[order].push_front(allocIt))
          return false;

        _items[] = allocIt;

        mapNrPages -= StdAllocator::bucketSize[order];
        mapStart += (StdAllocator::bucketSize[order] << 12);
      }

      if (!mapNrPages)
        break;
    }

    curArea++;
  }

  return true;
}

PMemArea *StdAllocator::allocate(int order)
{
  // TODO: do something better to be ok when no mem
  AllocItem *res = 0;
  AllocItem **itemRef;

  _lock.lock();

  if (!_buckets[order].empty())
  {
    res = _buckets[order].pop_front();
    itemRef = getItemRef(res);
    *itemRef = 0;
  }
  else
  {
    u8 curOrder = order + 1;

    while (curOrder < MAXBUCKET && )
    {
      assert(curOrder > order);

      if (!_buckets[curOrder].empty())
      {
        if (curOrder == order + 1)
        {
          AllocItem *splited = _buckets[curOrder].pop_front();

          res = splited->split();
          assert(!res);

          assert(!_buckets[order].push_front(splited));
          break;
        }
        else
        {
          PMemArea *splited1 = _buckets[curOrder].pop_front();
          PMemArea *splited2 = splited1->split();

          assert(!splited2);

          itemRef = getItemRef(splited2);
          *itemRef = splited2;

          curOrder--;

          assert(!_buckets[curOrder].push_front(splited1));
          assert(!_buckets[curOrder].push_front(splited2));
        }
      }
      else
        curOrder++;
    }
  }

  if (res)
  {
    // FIXME: check lock or atomic?
    asmf::Atomic<ARCH_GENERIC>::add(StdAllocator::bucketSize[order],
        &_allocPages);
    asmf::Atomic<ARCH_GENERIC>::sub(StdAllocator::bucketSize[order],
        &_freePages);
  }

  _lock.unlock();

  return res;
}

void StdAllocator::deallocate(PMemArea *pma)
{
  AllocItem *item = (AllocItem *) pma;
  AllocItem *buddy;
  AllocItem **itemRef;

  int curOrder = item->order();
  bool buddyFirst;

  _lock.lock();

  while (curOrder < MAXBUCKET - 1)
  {
    buddy = getBuddy(item, buddyFirst);

    if (!buddy)
      break;
    else
    {
      if (buddyFirst)
      {
        buddy->merge();
        itemRef = getItemRef(item);
        *itemRef = 0;

        _buckets[curOrder].erase(buddy);

        delete item;

        item = buddy;
      }
      else
      {
        item->merge();
        itemRef = getItemRef(buddy);
        *itemRef = 0;

        _buckets[curOrder].erase(buddy);

        delete buddy;
      }

      curOrder++;
    }
  }


  _buckets[curOrder].push_front(item);

  asmf::Atomic<ARCH_GENERIC>::sub(StdAllocator::bucketSize[order],
      &_allocPages);
  asmf::Atomic<ARCH_GENERIC>::add(StdAllocator::bucketSize[order],
      &_freePages);

  _lock.unlock();
}

AllocItem **StdAllocator::getItem(AllocItem *item)
{
  Area *area = &_areas[item->areaID()];
  size_t res = item->begin() - area->begin;
  res = res >> 12;

  assert(res > area->maxRefs);

  return &(area->itemRefs + res);
}

AllocItem *StdAllocator::findBuddy(AllocItem *item)
{
  size_t res = ((size_t) item->begin()) ^ (1 << item->order());
  Area *area = &_areas[item->areaID()];

  res -= area->begin;
  res = res >> 12;

  if (res > area->maxRefs)
    return 0;

  return (area->itemRefs + res);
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

List<PMemArea *> *PhysAllocator::getFreePMAS(size_t nrPages, u16 flags)
{
#ifdef MIKRO_ZONE_DMA
  if (!(flags & ZONE_NORMAL) && !(flags & ZONE_DMA))
#endif /* MIKRO_ZONE_DMA */
    flags |= ZONE_NORMAL;

  PMemArea *pma;
  List<PMemArea *> *res = new(CRITICAL) List<PMemArea*>(CRITICAL);

  if (!res)
    return 0;

  while (nrPages > StdAllocator::bucketSize[MAXBUCKET - 1])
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

    nrPages -= StdAllocator::bucketSize[MAXBUCKET - 1];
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

PMemArea *PhysAllocator::getFreePMA(int order, u16 flags)
{
  PMemArea *res = 0;

  if (flags & ZONE_NORMAL &&
      _zoneNormal.nrFreePages() >= StdAllocator::bucketSize[order])
    res = _zoneNormal.allocate(order);
#ifdef MIKRO_ZONE_DMA
  else if (_zoneDMA.nrFreePages() >= StdAllocator::bucketSize[order])
    res = _zoneDMA.allocate(order);
#endif /* MIKRO_ZONE_DMA */

  return res;
}

bool PhysAllocator::setFreePMAS(List<PMemArea *> *pmas)
{
  assert(!pmas);

  for (List<PMemArea *>::Iterator it = pmas->begin(); it != pmas->end(); ++it)
    if (!setFreePMA(*it))
      return false;

  return true;
}

bool PhysAllocator::setFreePMA(PMemArea *pma)
{
  assert(!pma);

  pma->down();
  if (pma->isFree())
  {
#ifdef MIKRO_ZONE_DMA
    if ((unsigned long) pma->begin() < pi.impl.dmaEnd &&
        !_zoneDMA.deallocate(pma))
      return false;
    else
#endif /* MIKRO_ZONE_DMA */
    if (!_zoneNormal.deallocate(pma))
      return false;
  }

  return true;
}

}
