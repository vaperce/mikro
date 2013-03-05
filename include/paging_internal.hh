/**
 * \file paging_internal.hh
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief Paging internal tools
 */

#ifndef PAGING_INTERNAL
#define PAGING_INTERNAL

#define MAXBUCKET 11 // 42 seems to be too big

#include <list.hh>
#include <multiboot.h>
#include <set.hh>

/*
 * TODO:
 *  - check if KERNEL flag from PhysicalMemoryArea is necessary
 *
 */

namespace mem
{
  class VMemArea // Virtual Memory Area
  {
    public:
      enum Flags
      {
        KERNEL  = 0x10,
        SWAPPED = 0x20
      };

      VMemArea(void *vaddr_begin, unsigned long nr_pages)
        : _vaddr_begin(vaddr_begin)
      {
        _vaddr_end = (void *)
          ((unsigned long) vaddr_begin + (nr_pages << 12) - 1);
      }

      VMemArea(void *vaddr_begin, void *vaddr_end)
        : _vaddr_begin(vaddr_begin), _vaddr_end(vaddr_end)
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

    private:
      unsigned int _flags;

      void *_vaddr_begin;
      void *_vaddr_end;
  };

  class PMemArea // Physical Memory Area
  {
    public:
      PMemArea(void *paddr_begin, unsigned long nr_pages)
        : _paddr_begin(paddr_begin), _count(0)
      {
        _paddr_end = (void *) ((unsigned long) paddr_begin + nr_pages);
        _order = computeOrder();
      }

      PMemArea(void *paddr_begin, void *paddr_end)
        : _paddr_begin(paddr_begin), _paddr_end(paddr_end),
        _count(0)
      {
        _order = computeOrder()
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

      bool isFree()
      {
        return !_count;
      }

      void *begin()
      {
        return _paddr_begin;
      }

      void *end()
      {
        return _paddr_end;
      }

      int order()
      {
        return _order;
      }

    private:
      void *_paddr_begin;
      void *_paddr_end;

      unsigned int _count;
      int _order;

      int computeOrder();
  };

  class ZoneAllocator
  {
    public:
      bool init(unsigned long start, size_t nrPages, Set<PMemArea> &reserved,
          Set<PMemArea> &mapped);

      bool allocate(size_t nrPages, PMemArea &pma);
      bool deallocate(PMemArea &pma);

      bool freeSet(PMemArea *pma)
      {
        _pmas.push_front(pma);
      }

      PMemArea *freeGet()
      {
        return _pmas.pop_front();
      }

      size_t freeNr()
      {
        return _listFree.size();
      }

      unsigned long begin()
      {
        return _startAddr;
      }

      unsigned long end()
      {
        return _startAddr + (_nrPages << 12) - 1;
      }

      size_t totPages()
      {
        return _totPages;
      }

      size_t allocPages()
      {
        return _allocPages;
      }

    private:
      struct Bucket
      {
        List<PMemArea> pmas;
        // spinlock
      };

      void split(PMemArea &from, PMemArea &to1, PMemArea &to2);

      Bucket _buckets[MAXBUCKET];
      List<PMemArea> _listFree;

      unsigned long _startAddr;
      size_t _nrPages;

      size_t _totPages;
      size_t _allocPages;
  };

  struct PhysAllocator
  {
    ZoneAllocator _zoneDMA;
    ZoneAllocator _zoneKernel;
    ZoneAllocator _zoneHigh;
  };

  class PagingInternal
  {
    public:
      PagingInternal(const unsigned long offset)
        : _kernelOffset(offset)
       { }

      virtual bool init(multiboot_info_t *info) = 0;

      /*
       * WARNING:
       * ********
       * Make sure your don't modify any kernel memory structures before
       * calling this fonction!!!
       */
      // TODO: enough free page checking
      PMemArea *getFreePMA(size_t nr_page, bool kernel);
      bool setFreePMA(void *vaddr);

      unsigned long kernelOffset()
      {
        return _kernelOffset;
      }

      virtual void pageTables_create(void **vaddr, void **paddr) = 0;
      virtual void pageTables_add(void *pd_vaddr, void *paddr, void *vaddr,
          char rights, bool kernel) = 0;
      virtual void pageTables_change(void *pd_vaddr, char rights) = 0;
      virtual void pageTables_attachKernel(void *pd_vaddr);
      virtual void pageTables_free(void *pd_vaddr, void *vaddr) = 0;

      virtual void *mapInAD(void *paddr, Set<VMemArea> &vmas) = 0;
      virtual void leaveMapInAD(void *vaddr, Set<VMemArea> &vmas) = 0;

      void *phys2virt(void *paddr)
      {
        return (char *) paddr + _kernelOffset;
      }

      void *virt2phys(void *vaddr)
      {
        return (char *) vaddr - _kernelOffset;
      }

    protected:
      bool reservedMemory(multiboot_info_t *info, Set<PMemArea> &reserved);
      void clearPage(void *page);

      const unsigned long _kernelOffset;
      PhysAllocator _physAllocator;
  };

}

#endif /* !PAGING_INTERNAL */
