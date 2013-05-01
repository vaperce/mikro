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

StdAllocator::AllocItem *StdAllocator::AllocItem::split()
{
  assert(!_order);
  size_t newNrPages = nrPages() >> 1;

  _order--;
  _paddr_end = (void *) ((size_t) _paddr_begin + (newNrPages << 12) - 1);

  return new(CRITICAL) AllocItem((void *) ((size_t) _paddr_begin +
        (newNrPages << 12)), _order, _areaID);
}

void StdAllocator::AllocItem::merge()
{
  size_t newNrPages = nrPages() << 1;

  _order++;
  _paddr_end = (void *) ((size_t) _paddr_begin + (newNrPages << 12) - 1);
}

u8 StdAllocator::computeOrder(u32 nrPage)
{
  if (nrPage > StdAllocator::bucketSize[PALLOC_MAXBUCKET - 1])
    return PALLOC_MAXBUCKET;

  for (int i = PALLOC_MAXBUCKET - 2; i >= 0; i--)
    if (nrPage > StdAllocator::bucketSize[i])
      return i + 1;

  return 0;
}

StdAllocator::StdAllocator()
  : _areas(0), _nrAreas(0), _startAddr(0), _nrPages(0), _freePages(0),
    _allocPages(0), _realNrPages(0)
{ }

bool StdAllocator::init(size_t start, u32 nrPages,
    Set<PMemArea> &allocatableAreas, void *preAlloc)
{
  _startAddr = start;
  _nrPages = nrPages;

  size_t endZone = start + (nrPages << 12) - 1;

  size_t mapStart;
  size_t mapNrPages;

  AllocItem *allocIt;

  for (Set<PMemArea>::Iterator it = allocatableAreas.begin();
      it != allocatableAreas.end(); ++it)
  {
    if ((unsigned long) (*it).end() < start ||
        (unsigned long) (*it).begin() > endZone)
      continue;

    _nrAreas++;
  }

  _areas = new Area[_nrAreas];
  size_t curArea = 0;

  for (Set<PMemArea>::Iterator it = allocatableAreas.begin();
      it != allocatableAreas.end(); ++it)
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

    _areas[curArea].begin = mapStart;
    _areas[curArea].itemRefs = (AllocItem **) preAlloc;
    _areas[curArea].maxRefs = mapNrPages;
    _realNrPages += mapNrPages;
    preAlloc = (void *) ((size_t) preAlloc + mapNrPages * sizeof(void *));

    size_t refOff = 0;

    for (int order = PALLOC_MAXBUCKET - 1; order >= 0; --order)
    {
      while (mapNrPages >= StdAllocator::bucketSize[order])
      {
        allocIt = new AllocItem((void *) mapStart, order, curArea);

        if (!allocIt)
          return false;

        _buckets[order].push_front(allocIt);
        _areas[curArea].itemRefs[refOff] = allocIt;

        mapNrPages -= StdAllocator::bucketSize[order];
        mapStart += (StdAllocator::bucketSize[order] << 12);
        refOff += StdAllocator::bucketSize[order];
      }

      if (!mapNrPages)
        break;
    }

    curArea++;
  }

  _freePages = _realNrPages;

  return true;
}

PMemArea *StdAllocator::fakeAllocate(size_t paddr, u8 order)
{
  size_t areaID = 0;

  for (size_t i = 0; i < _nrAreas; i++)
    if (paddr >= _areas[i].begin &&
        paddr + (bucketSize[order] << 12) <=
        _areas[i].begin + (_areas[i].maxRefs << 12))
    {
      areaID = i;
      break;
    }

  return new AllocItem((void *) paddr, order, areaID);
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

    while (curOrder < PALLOC_MAXBUCKET)
    {
      assert(!(curOrder > order));

      if (!_buckets[curOrder].empty())
      {
        if (curOrder == order + 1)
        {
          AllocItem *splited = _buckets[curOrder].pop_front();

          res = splited->split();
          assert(!res);

          _buckets[order].push_front(splited);
          break;
        }
        else
        {
          AllocItem *splited1 = _buckets[curOrder].pop_front();
          AllocItem *splited2 = splited1->split();

          assert(!splited2);

          itemRef = getItemRef(splited2);
          *itemRef = splited2;

          curOrder--;

          _buckets[curOrder].push_front(splited1);
          _buckets[curOrder].push_front(splited2);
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

  while (curOrder < PALLOC_MAXBUCKET - 1)
  {
    buddy = findBuddy(item, buddyFirst);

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

  asmf::Atomic<ARCH_GENERIC>::sub(StdAllocator::bucketSize[item->order()],
      &_allocPages);
  asmf::Atomic<ARCH_GENERIC>::add(StdAllocator::bucketSize[item->order()],
      &_freePages);

  _lock.unlock();
}

StdAllocator::AllocItem**
  StdAllocator::getItemRef(StdAllocator::AllocItem *item)
{
  Area *area = &_areas[item->areaID()];
  size_t res = (size_t) item->begin() - area->begin;
  res = res >> 12;

  assert(res > area->maxRefs);

  return &area->itemRefs[res];
}

StdAllocator::AllocItem *StdAllocator::findBuddy(StdAllocator::AllocItem *item,
    bool &firstOne)
{
  size_t res = ((size_t) item->begin()) ^ (1 << item->order());
  Area *area = &_areas[item->areaID()];

  res -= area->begin;
  res = res >> 12;

  if (res > area->maxRefs)
    return 0;

  AllocItem *resItem = area->itemRefs[res];
  firstOne =
    ((size_t) resItem < (((size_t) item->begin() - area->begin) >> 12));

  return resItem;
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

bool PhysAllocator::init(Set<PMemArea> &allocatableAreas, void *prealloc,
    size_t zoneNormalBegin, size_t maxAddr)
{
#ifdef MIKRO_ZONE_DMA
  if (!_zoneDMA.init(0x0, (zoneNormalBegin >> 12), allocatableAreas, prealloc))
    return false;

  prealloc = (size_t *) prealloc + _zoneDMA.realNrPages();
#endif /* MIKRO_ZONE_DMA */

  if (!_zoneNormal.init(zoneNormalBegin, (maxAddr >> 12) + 1, allocatableAreas,
        prealloc))
    return false;

  return true;
}

List<PMemArea *> *PhysAllocator::fakeAllocate(size_t paddr, size_t nrPages,
    bool zoneDMA)
{
  PMemArea *pma;
  List<PMemArea *> *res = new List<PMemArea*>(CRITICAL);

  if (!res)
    return 0;

  while (nrPages > StdAllocator::bucketSize[PALLOC_MAXBUCKET - 1])
  {
    pma = fakeAllocateOrder(paddr, PALLOC_MAXBUCKET - 1, zoneDMA);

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

    nrPages -= StdAllocator::bucketSize[PALLOC_MAXBUCKET - 1];
  }

  if (nrPages)
  {
    pma = fakeAllocateOrder(paddr, StdAllocator::computeOrder(nrPages),
        zoneDMA);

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

List<PMemArea *> *PhysAllocator::allocate(size_t nrPages, u16 flags)
{
#ifdef MIKRO_ZONE_DMA
  if (!(flags & ZONE_NORMAL) && !(flags & ZONE_DMA))
#endif /* MIKRO_ZONE_DMA */
    flags |= ZONE_NORMAL;

  PMemArea *pma;
  List<PMemArea *> *res = new(CRITICAL) List<PMemArea*>(CRITICAL);

  if (!res)
    return 0;

  while (nrPages > StdAllocator::bucketSize[PALLOC_MAXBUCKET - 1])
  {
    pma = allocateOrder(PALLOC_MAXBUCKET - 1, flags);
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

    nrPages -= StdAllocator::bucketSize[PALLOC_MAXBUCKET - 1];
  }

  if (nrPages)
  {
    pma = allocateOrder(StdAllocator::computeOrder(nrPages), flags);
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

void PhysAllocator::deallocate(List<PMemArea *> *pmas)
{
  assert(!pmas);

  for (List<PMemArea *>::Iterator it = pmas->begin(); it != pmas->end(); ++it)
    deallocateOrder(*it);
}

PMemArea *PhysAllocator::fakeAllocateOrder(size_t paddr, u8 order,
    bool zoneDMA)
{
  PMemArea *res = 0;

#ifdef MIKRO_ZONE_DMA
  if (zoneDMA)
    res = _zoneDMA.fakeAllocate(paddr, order);
  else
#else /* MIKRO_ZONE_DMA */
  (void) zoneDMA;
#endif /* MIKRO_ZONE_DMA */
    res = _zoneNormal.fakeAllocate(paddr, order);

  res->up();

 return res;
}

PMemArea *PhysAllocator::allocateOrder(u8 order, u16 flags)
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

void PhysAllocator::deallocateOrder(PMemArea *pma)
{
  pma->down();
  if (pma->isFree())
  {
#ifdef MIKRO_ZONE_DMA
    if ((unsigned long) pma->begin() < pi.impl.dmaEnd)
      _zoneDMA.deallocate(pma);
    else
#endif /* MIKRO_ZONE_DMA */
      _zoneNormal.deallocate(pma);
  }
}

}
