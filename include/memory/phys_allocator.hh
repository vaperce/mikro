/**
 * \file phys_allocator.hh
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief Page physical allocator
 */

#ifndef PHYS_ALLOCATOR_HH_
#define PHYS_ALLOCATOR_HH_

#include "arch/asm.hh"
#include "config.hh"
#include "list_embedded.hh"
#include "set.hh"
#include "spinlock.hh"

#define PALLOC_MAXBUCKET 11

namespace mem
{
  class PMemArea // Physical Memory Area
  {
    public:
      PMemArea(void *paddr_begin, unsigned long nrPages)
        : _paddr_begin(paddr_begin), _count(0)
      {
        _paddr_end = (void *) ((unsigned long) paddr_begin +
            ((nrPages - 1) << 12) + 0xFFF);
      }

      PMemArea(void *paddr_begin, void *paddr_end)
        : _paddr_begin(paddr_begin), _paddr_end(paddr_end), _count(0)
      { }

      bool operator <(const PMemArea &pma) const
      {
        return (unsigned long) _paddr_begin < (unsigned long) pma._paddr_begin;
      }

      void up()
      {
        asmf::Atomic<ARCH_GENERIC>::inc(&_count);
      }

      void down()
      {
        asmf::Atomic<ARCH_GENERIC>::dec(&_count);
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

    protected:
      void *_paddr_begin;
      void *_paddr_end;

      unsigned int _count;
  };

  class StdAllocator
  {
    public:
      StdAllocator();

      bool init(size_t start, size_t nrPages, Set<PMemArea> &allocatableAreas,
          void *preAlloc);

      PMemArea *fakeAllocate(size_t paddr, u8 order);

      PMemArea *allocate(int order);
      void deallocate(PMemArea *pma);

      void *begin()
      {
        return (void *) _startAddr;
      }

      void *end()
      {
        return (void *) (_startAddr + (_nrPages << 12) - 1);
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

      size_t realNrPages()
      {
        return _realNrPages;
      }

      static unsigned int bucketSize[];
      static u8 computeOrder(size_t nrPage);

    private:
      class AllocItem
        : public PMemArea, public ListEmbeddedItem<AllocItem>
      {
        public:
          AllocItem(void *paddr_begin, u8 order, size_t areaID)
            : PMemArea(paddr_begin, StdAllocator::bucketSize[order]),
              _order(order), _areaID(areaID)
          { }

          u8 order()
          {
            return _order;
          }

          size_t areaID()
          {
            return _areaID;
          }

          AllocItem *split();
          void merge();

        private:
          u8 _order;
          size_t _areaID;
      };

      struct Area
      {
        size_t begin;
        AllocItem **itemRefs;
        size_t maxRefs;
      };

      /*
       * Memory footprint of this allocator (only to find a buddy) is:
       *  - ~0.10% on a 32bit machine
       *  - ~0.20% on a 64bit machine
       */
      Area *_areas;
      size_t _nrAreas;
      ListEmbedded<AllocItem> _buckets[PALLOC_MAXBUCKET];

      AllocItem *findBuddy(AllocItem *item, bool &firstOne);
      AllocItem **getItemRef(AllocItem *item);

      size_t _startAddr;
      size_t _nrPages;

      size_t _freePages;
      size_t _allocPages;
      size_t _realNrPages;


      SpinlockInt _lock;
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
      bool init(Set<PMemArea> &allocatableAreas, void *prealloc,
          size_t zoneNormalBegin, size_t maxAddr);

      List<PMemArea *> *fakeAllocate(size_t paddr, size_t nrPages,
          bool zoneDMA = false);
      List<PMemArea *> *allocate(size_t nrPages, u16 flags);
      void deallocate(List<PMemArea *> *pmas);

      PMemArea *fakeAllocateOrder(size_t paddr, u8 order,
          bool zoneDMA = false);
      PMemArea *allocateOrder(u8 order, u16 flags);
      void deallocateOrder(PMemArea *pma);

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
