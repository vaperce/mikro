/**
 * \file phys_allocator.hh
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief Page physical allocator
 */

#ifndef PHYS_ALLOCATOR_HH_
#define PHYS_ALLOCATOR_HH_

#include "config.hh"
#include "map.hh"
#include "set.hh"

#define MAXBUCKET 11

namespace mem
{
  class PMemArea // Physical Memory Area
  {
    public:
      PMemArea(void *paddr_begin, unsigned long nrPages, int order = -1)
        : _paddr_begin(paddr_begin), _count(0)
      {
        _paddr_end = (void *) ((unsigned long) paddr_begin +
            ((nrPages - 1) << 12) + 0xFFF);
        // TODO: optim here
        if (order == -1)
          _order = computeOrder(nrPages);
        else
          _order = order;
      }

      PMemArea(void *paddr_begin, void *paddr_end, int order = -1)
        : _paddr_begin(paddr_begin), _paddr_end(paddr_end), _count(0)
      {
        // TODO: optim here
        if (order == -1)
          _order = computeOrder(nrPages());
        else
          _order = order;
      }

      bool operator <(const PMemArea &pma) const
      {
        return (unsigned long) _paddr_begin < (unsigned long) pma._paddr_begin;
      }

      void up()
      {
        _count++; // TODO: must be atomic inc in SMP
      }

      void down()
      {
        _count--; // TODO: must be atomic dec in SMP
      }

      bool isFree() const
      {
        return !_count;
      }

      void *begin() const
      {
        return _paddr_begin;
      }

      void *end() const
      {
        return _paddr_end;
      }

      size_t nrPages() const
      {
        return ((size_t) _paddr_end - (size_t) _paddr_begin + 1) >> 12;
      }

      int order() const
      {
        return _order;
      }

      PMemArea *halfSplit();

      static int computeOrder(size_t nrPage);

    private:
      void *_paddr_begin;
      void *_paddr_end;

      unsigned int _count;
      int _order;
  };

  class StdAllocator
  {
    public:
      StdAllocator()
        : _startAddr(0), _nrPages(0), _freePages(0), _allocPages(0)
      { }

      bool init(unsigned long start, size_t nrPages, size_t nrPageRealStart,
          Set<PMemArea> &toSet);

      PMemArea *allocate(int order);
      bool deallocate(PMemArea *pma);

      unsigned long begin()
      {
        return _startAddr;
      }

      unsigned long end()
      {
        return _startAddr + (_nrPages << 12) - 1;
      }

      size_t nrPages()
      {
        return _nrPages;
      }

      size_t nrFreePages()
      {
        return _freePages;
      }

      size_t nrAllocPages()
      {
        return _allocPages;
      }

      static unsigned int bucketSize[];

    private:
      struct Bucket
      {
        Bucket()
          : pmas(CRITICAL)
        { }

        Map<unsigned long, PMemArea *> pmas;
        // spinlock
      };

      Bucket _buckets[MAXBUCKET];
      unsigned long _startAddr;
      size_t _nrPages;
      size_t _freePages;
      size_t _allocPages;
  };

  // TODO: review not working Reserved Allocator
  class ReservedAllocator
  {
    public:
      ReservedAllocator()
        : _pmas(0), _nrPmas(0)
      { }
      bool init(Set<PMemArea> &reserved);

      PMemArea *allocate(void *paddr, size_t nrPages);
      bool deallocate(PMemArea *pma);

    private:
      class PMemAreaBitField
      {
        public:
          bool init(void *begin, size_t nrPages);

          ~PMemAreaBitField()
          {
            delete [] _bitField;
          }

          void *begin()
          {
            return _begin;
          }

          void *end()
          {
            return (void *) ((unsigned long) _begin + ((_nrPages - 1) << 12) +
                0xFFF);
          }

          size_t nrPages()
          {
            return _nrPages;
          }

          void set(unsigned long off)
          {
            _bitField[off >> 8] |= (off & 0xFF);
          }

          void unset(unsigned long off)
          {
            _bitField[off >> 8] &= ~(off & 0xFF);
          }

          bool test(unsigned long off)
          {
            return _bitField[off >> 8] & (off & 0xFF);
          }

        private:

        void *_begin;
        size_t _nrPages;

        char *_bitField;
      };

      PMemAreaBitField *_pmas;
      unsigned int _nrPmas;
      // spinlock
  };

  class PhysAllocator
  {
    public:
#ifdef MIKRO_ZONE_DMA
      bool initZoneDMA(unsigned long start, size_t nrPages,
          size_t nrPageRealStart, Set<PMemArea> &toSet)
      {
        return _zoneDMA.init(start, nrPages, nrPageRealStart, toSet);
      }
#endif /* MIKRO_ZONE_DMA */
      bool initZoneNormal(unsigned long start, size_t nrPages,
          size_t nrPageRealStart, Set<PMemArea> &toSet)
      {
        return _zoneNormal.init(start, nrPages, nrPageRealStart, toSet);
      }

      List<PMemArea *> *getFreePMAS(size_t nrPages, u16 flags);
      bool setFreePMAS(List<PMemArea *> *pmas);

      PMemArea *getFreePMA(int order, u16 flags);
      bool setFreePMA(PMemArea *pma);

      PMemArea *getReserved(void *paddr, size_t nrPages)
      {
        return _zoneReserved.allocate(paddr, nrPages);
      }

      bool leaveReserved(PMemArea *pma)
      {
        return _zoneReserved.deallocate(pma);
      }

    private:
#ifdef MIKRO_ZONE_DMA
      StdAllocator _zoneDMA;
#endif /* MIKRO_ZONE_DMA */
      StdAllocator _zoneNormal;
      ReservedAllocator _zoneReserved;
  };
}

#endif /* !PHYS_ALLOCATOR_HH_ */
