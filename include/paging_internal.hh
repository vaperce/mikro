/**
 * \file paging_internal.hh
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief Paging internal tools
 */

#ifndef PAGING_INTERNAL
#define PAGING_INTERNAL

#define MAXBUCKET 11 // 42 seems to be too big

#define MINRESERVED 42

#include <list.hh>
#include <multiboot.h>
#include <map.hh>
#include <set.hh>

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
        if (order == -1)
          _order = computeOrder(nrPages);
        else
          _order = order;
      }

      PMemArea(void *paddr_begin, void *paddr_end, int order = -1)
        : _paddr_begin(paddr_begin), _paddr_end(paddr_end),
        _count(0)
      {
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

      bool getFlag(u16 flag) const
      {
        return _flags & flag;
      }

      void setFlags(u16 flag)
      {
        _flags |= flag;
      }

      void unsetFlags(u16 flag)
      {
        _flags &= ~flag;
      }

      static int computeOrder(size_t nrPage);

    private:
      void *_paddr_begin;
      void *_paddr_end;

      unsigned int _count;
      int _order;
      u16 _flags;
  };

  class VMemArea // Virtual Memory Area
  {
    public:
      enum Flags
      {
        KERNEL  = 0x10,
        SWAPPED = 0x20
      };

      VMemArea(List<PMemArea *> *pmas, void *vaddr_begin,
          unsigned long nrPages)
        : _vaddr_begin(vaddr_begin), _pmas(pmas)
      {
        _vaddr_end = (void *)
          ((unsigned long) vaddr_begin + (nrPages << 12) - 1);
      }

      VMemArea(List<PMemArea *> *pmas, void *vaddr_begin, void *vaddr_end)
        : _vaddr_begin(vaddr_begin), _vaddr_end(vaddr_end), _pmas(pmas)
      { }

      bool operator <(const VMemArea &vma) const
      {
        return (unsigned long) _vaddr_begin < (unsigned long) vma._vaddr_begin;
      }

      bool getFlag(unsigned int flag)
      {
        return _flags & flag;
      }

      void setFlags(unsigned int flag)
      {
        _flags |= flag;
      }

      void unsetFlags(unsigned int flag)
      {
        _flags &= ~flag;
      }

      void *begin()
      {
        return _vaddr_begin;
      }

      void *end()
      {
        return _vaddr_end;
      }

      size_t nrPages()
      {
        return ((size_t) _vaddr_end - (size_t) _vaddr_begin + 1) >> 12;
      }

      List<PMemArea *> *getPMAS()
      {
        return _pmas;
      }

    private:
      unsigned int _flags;

      void *_vaddr_begin;
      void *_vaddr_end;

      List<PMemArea *> *_pmas;
  };

  class KernelReserve
  {
    public:
      KernelReserve()
        : _reserve(0), _nrReserved(0)
      { }

      struct ReservedPage
      {
        ReservedPage(void *paddr, void *vaddr)
          : paddr(paddr), vaddr(vaddr), next(0)
        { }

        void *paddr; // FIXME: really needed?
        void *vaddr;

        ReservedPage *next;
      };

      bool add(VMemArea &vma, long minus = 0);
      long status()
      {
        return MINRESERVED - _nrReserved;
      }

      void *get();

    private:
      ReservedPage *_reserve;
      long _nrReserved;
      // spin lock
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

      bool enabled()
      {
        return _nrPages;
      }

    private:
      struct Bucket
      {
        Bucket()
          : pmas(CRITICAL)
        { }

        Map<unsigned long, PMemArea *> pmas;
        // spinlock
      };

      void split(PMemArea *from, PMemArea **to1, PMemArea **to2);

      Bucket _buckets[MAXBUCKET];
      unsigned long _startAddr;
      size_t _nrPages;
      size_t _freePages;
      size_t _allocPages;
  };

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

  struct PhysAllocator
  {
// #ifdef MIKRO_ZONE_DMA
    StdAllocator _zoneDMA;
// #endif /* MIKRO_ZONE_DMA */
    StdAllocator _zoneNormal;

    ReservedAllocator _zoneReserved;
  };

  class PagingInternal
  {
    public:
      enum StartKernelMappingFlags
      {
        UNFREEABLE = 0x0,
        FREEABLE_NORMAL = 0x1,
// #ifdef MIKRO_ZONE_DMA
        FREEABLE_DMA = 0x3,
// #endif /* MIKRO_ZONE_DMA */
      };

      PagingInternal(const unsigned long kADBegin, const unsigned long kADEnd,
          const unsigned long uADBegin, const unsigned long uADEnd);
      virtual ~PagingInternal();

      virtual bool init(multiboot_info_t *info) = 0;

      List<PMemArea *> *getFreePMAS(size_t nrPages, u16 flags);
      bool setFreePMAS(List<PMemArea *> *pmas);

      PMemArea *getReserved(void *paddr, size_t nrPages)
      {
        return _physAllocator._zoneReserved.allocate(paddr, nrPages);
      }

      bool leaveReserved(PMemArea *pma)
      {
        return _physAllocator._zoneReserved.deallocate(pma);
      }

      void setUp(List<PMemArea *> *pmas);
      bool fitInAD(Set<VMemArea> &vmas, unsigned long addr, size_t nrPages,
          bool kernel);
      void *findInAD(Set<VMemArea> &vmas, size_t nrPages, bool kernel);

      unsigned long kernelADBegin()
      {
        return _kernelADBegin;
      }

      unsigned long kernelADEnd()
      {
        return _kernelADEnd;
      }

      unsigned long userADBegin()
      {
        return _userADBegin;
      }

      unsigned long userADEnd()
      {
        return _userADEnd;
      }

      /* Kernel page table management */
      virtual void pageTablesKernel_add(void *paddr, void *vaddr,
          size_t nrPages, u16 flags) = 0;
      virtual void pageTablesKernel_change(void *vaddr, size_t nrPages,
          u16 rights) = 0;
      virtual void pageTablesKernel_free(void *vaddr, size_t nrPages) = 0;

      /* User page table management */
      virtual bool pageTables_create(void **paddr, void **vaddr) = 0;
      virtual bool pageTables_add(void *pd_vaddr, void *paddr, void *vaddr,
          size_t nrPages, u16 flags) = 0;
      virtual bool pageTables_change(void *pd_vaddr, void *vaddr,
          size_t nrPages, u16 rights) = 0;
      virtual void pageTables_attachKernel(void *pd_vaddr) = 0;
      virtual bool pageTables_free(void *pd_vaddr, void *vaddr,
          size_t nrPages) = 0;

      KernelReserve kernelReserve;
      Set<VMemArea> kernelVMAS;
      // spin lock kernelVMAS

    protected:
      bool reservedMemory(multiboot_info_t *info, Set<PMemArea> &reserved,
          unsigned long &max);
      bool reverseSet(Set<PMemArea> &in, Set<PMemArea> &out,
          unsigned long max);
      VMemArea *addStartKernelMapping(const PMemArea &pma, char flags,
          Set<PMemArea> &startMapping, unsigned long vaddr = 0);
      void *bestArea(multiboot_info_t *info, unsigned long after, size_t size);

      void clearPage(void *page);

      void *temporaryMap(void *paddr);
      void temporaryUnmap(void *vaddr);

      bool kmap(void **paddr, void **vaddr, bool temporary = false);
      bool kunmap(void *vaddr);

      const unsigned long _kernelADBegin;
      const unsigned long _kernelADEnd;
      const unsigned long _userADBegin;
      const unsigned long _userADEnd;

      unsigned long divUp(unsigned long dividend, unsigned long divisor)
      {
        return (1 + ((dividend - 1) / divisor));
      }

      PhysAllocator _physAllocator;

    private:
      PMemArea *getFreePMA(int order, u16 flags);
      bool setFreePMA(PMemArea *pmas);

  };

}

#endif /* !PAGING_INTERNAL */
