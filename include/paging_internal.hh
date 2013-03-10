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
      PMemArea(void *paddr_begin, unsigned long nr_pages, int order = -1)
        : _paddr_begin(paddr_begin), _count(0)
      {
        _paddr_end = (void *) ((unsigned long) paddr_begin +
            ((nr_pages - 1) << 12) + 0xFFF);
        if (order == -1)
          _order = computeOrder();
        else
          _order = order;
      }

      PMemArea(void *paddr_begin, void *paddr_end, int order = -1)
        : _paddr_begin(paddr_begin), _paddr_end(paddr_end),
        _count(0)
      {
        if (order == -1)
          _order = computeOrder();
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

      bool getFlag(unsigned int flag) const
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

    private:
      void *_paddr_begin;
      void *_paddr_end;

      unsigned int _count;
      int _order;
      unsigned int _flags;

      int computeOrder();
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
          unsigned long nr_pages)
        : _vaddr_begin(vaddr_begin), _pmas(pmas)
      {
        _vaddr_end = (void *)
          ((unsigned long) vaddr_begin + (nr_pages << 12) - 1);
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

        void *paddr;
        void *vaddr;

        ReservedPage *next;
      };

      bool add(VMemArea &vma);
      bool add(VMemArea &vma, u32 minus);
      bool status()
      {
        return _nrReserved > MINRESERVED;
      }
      ReservedPage *get();

    private:
      ReservedPage *_reserve;
      unsigned long _nrReserved;
      // spin lock
  };

  class ZoneAllocator
  {
    public:
      ZoneAllocator()
        : _startAddr(0), _nrPages(0), _allocPages(0)
      { }

      bool init(unsigned long start, size_t nrPages, Set<PMemArea> &toSet);

      PMemArea *allocate(size_t nrPages);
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

      size_t allocPages()
      {
        return _allocPages;
      }

    private:
      struct Bucket
      {
        Map<unsigned long, PMemArea *> pmas;
        // spinlock
      };

      void split(PMemArea *from, PMemArea **to1, PMemArea **to2);

      Bucket _buckets[MAXBUCKET];
      unsigned long _startAddr;
      size_t _nrPages;
      size_t _allocPages;
  };

  struct PhysAllocator
  {
// #ifdef MIKRO_ZONE_DMA
    ZoneAllocator _zoneDMA;
// #endif /* MIKRO_ZONE_DMA */
    ZoneAllocator _zoneKernel;
    ZoneAllocator _zoneHigh;
  };

  class PagingInternal
  {
    public:
      PagingInternal(const unsigned long offset);
      virtual ~PagingInternal();

      virtual bool init(multiboot_info_t *info, Set<VMemArea> &kernelVMAS,
          KernelReserve &reserve) = 0;

      PMemArea *getFreePMA(size_t nr_page, char flags);
      bool setFreePMA(PMemArea *pma);

      unsigned long kernelOffset()
      {
        return _kernelOffset;
      }

      virtual void pageTables_create(void **vaddr, void **paddr) = 0;
      virtual void pageTables_add(void *pd_vaddr, void *paddr, void *vaddr,
          char rights, bool kernel) = 0;
      virtual void pageTables_change(void *pd_vaddr, char rights,
          bool kernel) = 0;
      virtual void pageTables_attachKernel(void *pd_vaddr) = 0;
      virtual void pageTables_free(void *pd_vaddr, void *vaddr,
          bool kernel) = 0;

      void *phys2virt(void *paddr)
      {
        return (char *) paddr + _kernelOffset;
      }

      void *virt2phys(void *vaddr)
      {
        return (char *) vaddr - _kernelOffset;
      }

    protected:
      bool reservedMemory(multiboot_info_t *info, Set<PMemArea> &reserved,
          unsigned long &max);
      bool addToSet(Set<PMemArea> &set, const PMemArea &pma);
      bool reverseSet(Set<PMemArea> &in, Set<PMemArea> &out,
          unsigned long max);
      VMemArea *addStartKernelMapping(const PMemArea &pma, char rights,
          bool freeable, Set<PMemArea> &startMapping,
          Set<VMemArea> &kernelVMAS);
      unsigned long maxStartAlloc(multiboot_info_t *info,
          unsigned long startAddr);

      void clearPage(void *page);

      const unsigned long _kernelOffset;
      PhysAllocator _physAllocator;
  };

}

#endif /* !PAGING_INTERNAL */
