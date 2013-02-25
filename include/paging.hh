/**
 * \file paging.hh
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief Paging entry point
 */

#ifndef PAGING
#define PAGING

#include <multiboot.h>
#include <set.hh>

struct PhysicalMemoryArea
{
  enum Flags
  {
    USER      = 0x0,
    KERNEL    = 0x1,
    RESERVED  = 0x2,
    SWAPPED   = 0x4
  };

  PhysicalMemoryArea(void *paddr_begin, unsigned long nr_pages)
    : paddr_begin(paddr_begin)
  {
    paddr_end = (void *) ((unsigned long) paddr_begin + nr_pages)
  }

  PhysicalMemoryArea(void *paddr_begin, void *paddr_end)
    : paddr_begin(paddr_begin), paddr_end(paddr_end)
  { }

  bool operator <(const PhysicalMemoryArea &pma) const
  {
    return (unsigned long) paddr_begin < (unsigned long) pma.paddr_begin;
  }

  void *paddr_begin;
  void *paddr_end;

  unsigned int count;
  unsigned int flags;
};

struct VirtualMemoryArea
{
  VirtualMemoryArea(void *paddr_begin, unsigned long nr_pages)
    : vaddr_begin(vaddr_begin)
  {
    vaddr_end = (void *) ((unsigned long) vaddr_begin + nr_pages)
  }

  VirtualMemoryArea(void *vaddr_begin, void *vaddr_end)
    : vaddr_begin(vaddr_begin), vaddr_end(vaddr_end)
  { }

  bool operator <(const VirtualMemoryArea &vma) const
  {
    return (unsigned long) vaddr_begin < (unsigned long) vma.vaddr_begin;
  }

  unsigned int flags;

  void *vaddr_begin;
  void *vaddr_end;
};

class AddressSpace
{
  pubic:
    AddressSpace();
    AddressSpace(void *begin, void *end);
    ~AddressSpace();

    bool mmap(const size_t nr_pages, char rights, void *vaddr);
    bool mmap(const void *paddr, const size_t nr_pages, void *vaddr);
    bool changeRights(void *vaddr, size_t nr_pages, char rights);
    bool munmap(void *vaddr, const size_t nr_pages);

  private:
    void *_paddr_pdt;
    Set<VirtualMemoryArea> _vma;
};

class PageTableHandlerGeneric
{
  public:
    PageTableHandlerGeneric(const void *limit, const void *offset)
      : _kernelLimit(limit), _kernelOffset(offset)
     { }

    virtual void *create() = 0;
    virtual void add(void *pd_addr, void *paddr, void *vaddr, char rights) = 0;
    virtual void change(void *pd_addr, char rights) = 0;
    virtual void attach_kernel(void *pd_addr);
    virtual void free(void *pd_addr, void *vaddr) = 0;

    void *kernelLimit()
    {
      return _kernelLimit;
    }

    void *phys2virt(void *paddr)
    {
      return paddr + _kernelOffset;
    }

    void *virt2phys(void *vaddr)
    {
      return vaddr - _kernelOffset;
    }

  private:
    const void *_kernelLimit;
    const void *_kernelOffset;
};

class Paging
{
  public:
    enum PageRights
    {
      READ    = 0x1,
      WRITE   = 0x2,
      EXEC    = 0x4,
      KERNEL  = 0x8
    };

    static bool init(multiboot_info_t *info);
    static PhysicalMemoryArea *getFreePMA(unsigned int nr_page, bool kernel);
    static PhysicalMemoryArea *setFreePMA(PhysicalMemoryArea &pma);

    static PageHandlerGeneric *pageHandler;

  private:
    static Set<PhysicalMemoryArea> _pmas;
};

#endif /* !PAGING */
