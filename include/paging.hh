/**
 * \file paging.hh
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief Paging entry point
 */

/*
 * Special thanks to Gabriel Laskar for his help and ideas to realise this
 * paging manager
 */

#ifndef PAGING
#define PAGING

#include <allocator.hh>
#include <list.hh>
#include <paging_internal.hh>
#include <set.hh>

# define PAGE_SIZE 0x1000

namespace mem
{
  enum PageFlags
  {
    READ            = 0x1,
    WRITE           = 0x2,
    EXEC            = 0x4,
    KERNEL          = 0x8,
    SHARED          = 0x10,
    CRITICAL        = 0x20,
    ZONE_DMA        = 0x40,
    ZONE_NORMAL     = 0x80,
    ZONE_RESERVED   = 0x100,
  };

  /**
   * \class AddressSpace
   * \brief handle user land address space
   */
  class AddressSpace
  {
    public:
      /**
       * \fn ~AddressSpace()
       * \brief destructor
       */
      ~AddressSpace();

      /**
       * \fn init
       * \brief init empty address space
       */
      bool init();

      /**
       * \fn mmap
       * \brief anonymous mapping of pages
       *
       * \param vaddr wanted start virtual address
       * \param nr_pages number of pages to map
       * \param flags page flags (see Paging::PageFlags)
       *
       * \return virtual address of mapped pages in this address space
       *
       */
      void *mmap(void *vaddr, const size_t nr_pages, u16 flags);

      /**
       * \fn mmap
       * \brief mapping physical of pages
       *
       * \param vaddr wanted start virtual address
       * \param paddr physical address
       * \param nr_pages number of pages to map
       * \param flags page flags (see Paging::PageFlags)
       *
       * \return virtual address of mapped pages in this address space
       *
       */
      void *mmap(void *vaddr, void *paddr, const size_t nr_pages, u16 flags);

      /**
       * \fn mmap
       * \brief shared mapping of pages
       *
       * \param ad address space where the pages to be shared reside
       * \param vaddr virtual address in ad of the pages to be shared
       *
       * \return virtual address of mapped pages in this address space
       *
       */
      void *mmap(const AddressSpace &ad, void *vaddr);

      /**
       * \fn changeRights
       * \brief change page rights (can't set SHARED)
       *
       * \param vaddr virtual address of the pages
       * \param rights new rights
       *
       */
      bool changeRights(void *vaddr, u16 flags);

      /**
       * \fn munmap
       * \brief unmap pages from this address space
       *
       * \param vaddr virtual address of the pages
       *
       */
      bool munmap(void *vaddr);

      /**
       * \fn getPDT
       * \brief return PDT physical address
       *
       */
      void *getPDT()
      {
        return _paddr_pdt;
      }

    private:
      AddressSpace()
      { }

      AddressSpace(PagingInternal *pi);

      void *_paddr_pdt;
      void *_vaddr_pdt;

      Set<VMemArea> _vmas;
      PagingInternal *_pi;

      friend class Paging;
  };

  /**
   * \class KernelAddressSpace
   * \brief handle kernel land address space (unique in class Paging)
   */
  class KernelAddressSpace
  {
    public:
      /**
       * \fn KernelAddressSpace
       * \brief constructor
       *
       * \param pi PagingInternal class for the architecture
       *
       */
      KernelAddressSpace(PagingInternal *pi)
        : _pi(pi)
      { }

      /**
       * \fn mmap
       * \brief anonymous mapping of pages
       *
       * \param vaddr wanted start virtual address
       * \param nr_pages number of pages to map
       * \param flags page flags
       *
       * \return virtual address of mapped pages in the kernel address space
       *
       */
      void *mmap(void *vaddr, const size_t nr_pages, u16 flags);

      /**
       * \fn mmap
       * \brief pysical mapping of pages
       *
       * \param vaddr wanted start virtual address
       * \param paddr physical address
       * \param nr_pages number of pages to map
       * \param flags page flags
       *
       * \return virtual address of mapped pages in the kernel address space
       *
       */
      void *mmap(void *vaddr, void *paddr, const size_t nr_pages, u16 flags);

      /**
       * \fn mmap
       * \brief shared with user land mapping of pages
       *
       * \param ad address space where the pages to be shared reside
       * \param vaddr virtual address in ad of the pages to be shared
       *
       * \return virtual address of mapped pages in the kernel address space
       *
       */
      void *mmap(const AddressSpace &ad, void *vaddr);

      /**
       * \fn changeRights
       * \brief change page rights (can't set SHARED)
       *
       * \param vaddr virtual address of the pages
       * \param rights new rights
       *
       */
      bool changeRights(void *vaddr, u16 rights);

      /**
       * \fn munmap
       * \brief unmap pages from the kernel address space
       *
       * \param vaddr virtual address of the pages
       *
       */
      bool munmap(void *vaddr);

    private:

      PagingInternal *_pi;
  };


  /**
   * kernel address space object
   */
  extern KernelAddressSpace kernelAD;


  /**
   * \class Paging
   * \brief handle kernl space Address Space (unique in class Paging)
   */
  class Paging
  {
    public:
      /**
       * \fn init
       * \brief init paging
       *
       * \param info multiboot header from bootloader
       *
       */
      static bool init(multiboot_info_t *info)
      {
        return _pi->init(info);
      }

      /**
       * \fn newAD
       * \brief get a new user land address space
       *
       */
      static AddressSpace *newAD()
      {
        AddressSpace *ad = new AddressSpace(_pi);
        if (!ad || !ad->init())
          return 0;

        return ad;
      }

      /**
       * \fn checkReserve
       * \brief checkKernelReserve
       *
       * !!! Must be done prior to any mmap !!!
       */
      static bool checkReserve();

    private:
      static PagingInternal *_pi;
  };

  inline void* alignOnPage(void* addr)
  {
    return (void*)(~0xfff & (size_t)addr);
  }
}

#endif /* !PAGING */
