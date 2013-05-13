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

unsigned int bucketAlign[] =
{
  0,
  1 << 12,
  3 << 12,
  7 << 12,
  15 << 12,
  31 << 12,
  63 << 12,
  127 << 12,
  255 << 12,
  511 << 12,
  1023 << 12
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
    if ((size_t) (*it).end() < start ||
        (size_t) (*it).begin() > endZone)
      continue;

    _nrAreas++;
  }

  _areas = new Area[_nrAreas];
  size_t curArea = 0;

  for (Set<PMemArea>::Iterator it = allocatableAreas.begin();
      it != allocatableAreas.end(); ++it)
  {
    if ((size_t) (*it).end() < start || (size_t) (*it).begin() > endZone)
      continue;

    if ((size_t) (*it).begin() < start)
      mapStart = start;
    else
      mapStart = (size_t) (*it).begin();

    if ((size_t) (*it).end() > endZone)
      mapNrPages = (endZone - mapStart + 1) >> 12;
    else
      mapNrPages = ((size_t) (*it).end() - mapStart + 1) >> 12;

    _areas[curArea].begin = mapStart;
    _areas[curArea].itemRefs = (AllocItem **) preAlloc;
    _areas[curArea].maxRefs = mapNrPages;
    _realNrPages += mapNrPages;
    preAlloc = (void *) ((size_t) preAlloc + mapNrPages * sizeof(void *));

    size_t refOff = 0;

    int order;
    while (mapNrPages)
    {
      /* Getting maximum order allocatable at this address */
      for (order = PALLOC_MAXBUCKET - 1; order >= 0; --order)
        if (!(mapStart & bucketAlign[order]) &&
            StdAllocator::bucketSize[order] <= mapNrPages)
          break;

      allocIt = new AllocItem((void *) mapStart, order, curArea);

      if (!allocIt)
        return false;

      _buckets[order].push_front(allocIt);
      _areas[curArea].itemRefs[refOff] = allocIt;

      mapNrPages -= StdAllocator::bucketSize[order];
      mapStart += (StdAllocator::bucketSize[order] << 12);
      refOff += StdAllocator::bucketSize[order];
    }

    curArea++;
  }

  _freePages = _realNrPages;

  return true;
}

PMemArea *StdAllocator::earlyAllocate(size_t paddr, u8 order)
{
  size_t areaID = getAreaID(paddr, order);
  size_t curPaddr = paddr;
  size_t maxPaddr = _areas[areaID].begin + (_areas[areaID].maxRefs << 12);

  u8 curOrder = order;
  AllocItem *item = 0;
  AllocItem **itemRef;

  while (curOrder < PALLOC_MAXBUCKET)
  {
    item = *getItemRef(curPaddr, areaID);
    if (item)
    {
      curOrder = item->order();
      break;
    }

    size_t buddyPaddr = curPaddr ^ (StdAllocator::bucketSize[curOrder] << 12);
    if (unlikely(buddyPaddr > maxPaddr))
      return 0;

    if (buddyPaddr < curPaddr)
      curPaddr = buddyPaddr;
    else if (unlikely(*getItemRef(buddyPaddr, areaID) != 0))
      return 0;

    curOrder++;
  }

  if (unlikely(!item))
    return 0;

  while (curOrder != order)
  {
    AllocItem *splited = item->split();
    itemRef = getItemRef(splited);
    *itemRef = splited;
    _buckets[curOrder--].erase(item);

    _buckets[curOrder].push_front(item);
    _buckets[curOrder].push_front(splited);

    if (paddr >= (size_t) splited->begin())
      item = splited;
  }

  _buckets[order].erase(item);
  itemRef = getItemRef(item);
  *itemRef = 0;

  _freePages -= StdAllocator::bucketSize[order];
  _allocPages += StdAllocator::bucketSize[order];

  return item;
}

PMemArea *StdAllocator::allocate(int order)
{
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

    // FIXME: optimize
    while (curOrder < PALLOC_MAXBUCKET)
    {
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

    if (!buddy || buddy->order() != curOrder)
      break;
    else
    {
      _buckets[curOrder].erase(buddy);
      itemRef = getItemRef(buddy);
      *itemRef = 0;

      if (buddyFirst)
      {
        buddy->merge();
        delete item;

        item = buddy;
      }
      else
      {
        item->merge();
        delete buddy;
      }

      curOrder++;
    }
  }


  _buckets[curOrder].push_front(item);
  itemRef = getItemRef(item);
  *itemRef = item;

  asmf::Atomic<ARCH_GENERIC>::sub(StdAllocator::bucketSize[curOrder],
      &_allocPages);
  asmf::Atomic<ARCH_GENERIC>::add(StdAllocator::bucketSize[curOrder],
      &_freePages);

  _lock.unlock();
}

StdAllocator::AllocItem**
  StdAllocator::getItemRef(size_t paddr, size_t areaID)
{
  Area *area = &_areas[areaID];
  size_t res = paddr - area->begin;
  res = res >> 12;

  assert(res > area->maxRefs);

  return &area->itemRefs[res];
}

StdAllocator::AllocItem *StdAllocator::findBuddy(StdAllocator::AllocItem *item,
    bool &firstOne)
{
  size_t res = ((size_t) item->begin()) ^
    (StdAllocator::bucketSize[item->order()] << 12);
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

size_t StdAllocator::getAreaID(size_t paddr, u8 order)
{
  size_t res = _nrAreas;

  for (size_t i = 0; i < _nrAreas; i++)
    if (paddr >= _areas[i].begin &&
        paddr + (bucketSize[order] << 12) <=
        _areas[i].begin + (_areas[i].maxRefs << 12))
    {
      res = i;
      break;
    }

  assert(res == _nrAreas);
  return res;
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
List<PMemArea *> *PhysAllocator::earlyAllocate(size_t paddr, size_t nrPages,
    bool zoneDMA)
{
  PMemArea *pma;
  List<PMemArea *> *res = new List<PMemArea*>(CRITICAL);

  if (!res)
    return 0;

  while (nrPages > StdAllocator::bucketSize[PALLOC_MAXBUCKET - 1])
  {
    pma = earlyAllocateOrder(paddr, PALLOC_MAXBUCKET - 1, zoneDMA);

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
    pma = earlyAllocateOrder(paddr, StdAllocator::computeOrder(nrPages),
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

PMemArea *PhysAllocator::earlyAllocateOrder(size_t paddr, u8 order,
    bool zoneDMA)
{
  PMemArea *res = 0;

#ifdef MIKRO_ZONE_DMA
  if (zoneDMA)
    res = _zoneDMA.earlyAllocate(paddr, order);
  else
#else /* MIKRO_ZONE_DMA */
  (void) zoneDMA;
#endif /* MIKRO_ZONE_DMA */
    res = _zoneNormal.earlyAllocate(paddr, order);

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
    if ((size_t) pma->begin() < pi.impl.dmaEnd)
      _zoneDMA.deallocate(pma);
    else
#endif /* MIKRO_ZONE_DMA */
      _zoneNormal.deallocate(pma);
  }
}

void PhysAllocator::deallocateOne(size_t paddr)
{
#ifdef MIKRO_ZONE_DMA
  if ((size_t) paddr < pi.impl.dmaEnd)
    _zoneDMA.deallocateOne(paddr);
  else
#endif /* MIKRO_ZONE_DMA */
    _zoneNormal.deallocateOne(paddr);
}

}
