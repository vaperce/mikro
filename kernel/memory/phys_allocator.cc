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

PMemArea *PMemArea::halfSplit()
{
  assert(_order == -1);
  size_t newNrPages = nrPages() >> 1;

  _order--;
  _paddr_end = (void *) ((size_t) _paddr_begin + (newNrPages << 12) - 1);

  return new(CRITICAL) PMemArea((void *) ((size_t) _paddr_begin +
        (newNrPages << 12)), newNrPages, _order);
}

int PMemArea::computeOrder(size_t nrPage)
{
  if (nrPage > StdAllocator::bucketSize[MAXBUCKET - 1])
    return -1;

  for (int i = MAXBUCKET - 1; i > 0; i--)
  {
    if (nrPage > StdAllocator::bucketSize[i - 1] &&
        nrPage <= StdAllocator::bucketSize[i])
      return i;
  }

  return 0;
}

StdAllocator::StdAllocator()
  : _startAddr(0), _nrPages(0), _freePages(0), _allocPages(0)
{
  for (u32 i = 0; i < MAXBUCKET; i++)
    _buckets[i].setNewFlags(CRITICAL);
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
      while (mapNrPages >= StdAllocator::bucketSize[order])
      {
        tmpPMA = new PMemArea((void *) mapStart,
            StdAllocator::bucketSize[order], order);
        if (!tmpPMA)
          return false;

        Pair<Map<unsigned long, PMemArea*>::Iterator, bool> ins_res =
          _buckets[order].insert(make_pair(mapStart, tmpPMA));
        if (ins_res.first == _buckets[order].end())
          return false;

        mapNrPages -= StdAllocator::bucketSize[order];
        mapStart += (StdAllocator::bucketSize[order] << 12);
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

  _lock.lock();

  if (!_buckets[order].empty())
  {
    it = _buckets[order].begin();
    res = (*it).second;
    _buckets[order].erase(it);
  }
  else
  {
    int curOrder = order + 1;

    while (true)
    {
      if (!_buckets[curOrder].empty())
      {
        if (curOrder == order + 1)
        {
          PMemArea *splited;

          it = _buckets[curOrder].begin();
          splited = (*it).second;
          res = splited->halfSplit();

          if (!splited)
          {
            _lock.unlock();
            return 0;
          }

          _buckets[curOrder].erase(it);
          Pair<Map<unsigned long, PMemArea *>::Iterator, bool> ins_res =
            _buckets[curOrder].insert(
                make_pair((unsigned long) splited->begin(), splited));

          if (ins_res.first == _buckets[curOrder].end())
          {
            delete splited;
            break;
          }

          break;
        }
        else
        {
          PMemArea *splited1;
          PMemArea *splited2;

          it = _buckets[curOrder].begin();
          splited1 = (*it).second;
          splited2 = splited1->halfSplit();

          if (!splited2)
          {
            _lock.unlock();
            return 0;
          }

          _buckets[curOrder].erase(it);

          curOrder--;
          Pair<Map<unsigned long, PMemArea *>::Iterator, bool> ins_res1 =
            _buckets[curOrder].insert(
                make_pair((unsigned long) splited1->begin(), splited1));

          if (ins_res1.first == _buckets[curOrder].end())
          {
            delete splited1;
            delete splited2;
            break;
          }

          Pair<Map<unsigned long, PMemArea *>::Iterator, bool> ins_res2 =
            _buckets[curOrder].insert(
                make_pair((unsigned long) splited2->begin(), splited2));

          if (ins_res2.first == _buckets[curOrder].end())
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
      }
    }
  }

  if (res)
  {
    asmf::Atomic<ARCH_GENERIC>::add(StdAllocator::bucketSize[order],
        &_allocPages);
    asmf::Atomic<ARCH_GENERIC>::sub(StdAllocator::bucketSize[order],
        &_freePages);
  }

  _lock.unlock();

  return res;
}

bool StdAllocator::deallocate(PMemArea *pma)
{
  bool res = false;
  unsigned long buddyAddr;
  int order = pma->order();
  int curOrder = pma->order();
  Map<unsigned long, PMemArea *>::Iterator it;

  _lock.lock();

  while (true)
  {
    buddyAddr = (unsigned long) pma->begin() ^
        StdAllocator::bucketSize[pma->order()];

    it = _buckets[pma->order()].find(buddyAddr);
    if (it != _buckets[pma->order()].end())
    {
      if (buddyAddr < (unsigned long) pma->begin())
        *pma = PMemArea((void *) buddyAddr, pma->end(), pma->order() + 1);
      else
        *pma = PMemArea(pma->begin(), (*it).second->end() , pma->order() + 1);

      delete (*it).second;
      _buckets[pma->order()].erase(it);

      if (curOrder == MAXBUCKET - 1)
        break;

      curOrder++;
    }
    else
      break;
  }

  Pair<Map<unsigned long, PMemArea *>::Iterator, bool> ins_res =
    _buckets[curOrder].insert(
        make_pair((unsigned long) pma->begin(), pma));

  res = (ins_res.first != _buckets[curOrder].end());

  if (res)
  {
    asmf::Atomic<ARCH_GENERIC>::sub(StdAllocator::bucketSize[order],
        &_allocPages);
    asmf::Atomic<ARCH_GENERIC>::add(StdAllocator::bucketSize[order],
        &_freePages);
  }

  _lock.unlock();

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
