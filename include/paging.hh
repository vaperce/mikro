/**
 * \file paging.hh
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief Paging entry point
 */

#ifndef PAGING
#define PAGING

#include <list.hh>
#include <paging_internal.hh>
#include <set.hh>

namespace mem
{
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
       * \fn mmap
       * \brief anonymous mapping of pages
       *
       * \param nr_pages number of pages to map
       * \param flags page flags (see Paging::PageFlags)
       *
       * \return virtual address of mapped pages in this address space
       *
       */
      void *mmap(const size_t nr_pages, char flags);

      /**
       * \fn mmap
       * \brief mapping of pages at a certain physical address
       *
       * \param paddr start physical address to be mapped
       * \param nr_pages number of pages to map
       * \param flags page flags (see Paging::PageFlags)
       *
       * \return virtual address of mapped pages in this address space
       *
       */
      void *mmap(const void *paddr, const size_t nr_pages, u16 flags);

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
      void *mmap(const AddressSpace &ad, const void *vaddr);

      /**
       * \fn changeRights
       * \brief change page rights (can't set SHARED)
       *
       * \param vaddr virtual address of the pages
       * \param rights new rights
       *
       */
      bool changeRights(void *vaddr, char rights);

      /**
       * \fn munmap
       * \brief unmap pages from this address space
       *
       * \param vaddr virtual address of the pages
       *
       */
      bool munmap(void *vaddr);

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
      KernelAddressSpace(PagingInternal *pi);

      /**
       * \fn ~KernelAddressSpace
       * \brief destructor
       *
       */
      ~KernelAddressSpace();

      /**
       * \fn mmap
       * \brief anonymous mapping of pages
       *
       * \param nr_pages number of pages to map
       * \param rights page rights (see Paging::PageFlags, can't be SHARED)
       *
       * \return virtual address of mapped pages in the kernel address space
       *
       */
      void *mmap(const size_t nr_pages, u16 rights);

      /**
       * \fn mmap
       * \brief mapping of pages at a certain physical address
       *
       * \param paddr start physical address to be mapped
       * \param nr_pages number of pages to map
       * \param rights page rights (see Paging::PageFlags, can't be SHARED)
       *
       * \return virtual address of mapped pages in the kernel address space
       *
       */
      void *mmap(const void *paddr, const size_t nr_pages, u16 rights);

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
      void *mmap(const AddressSpace &ad, const void *vaddr);

      /**
       * \fn changeRights
       * \brief change page rights (can't set SHARED)
       *
       * \param vaddr virtual address of the pages
       * \param rights new rights
       *
       */
      bool changeRights(void *vaddr, char rights);

      /**
       * \fn munmap
       * \brief unmap pages from the kernel address space
       *
       * \param vaddr virtual address of the pages
       *
       */
      bool munmap(void *vaddr);

    private:
      KernelReserve _kernelReserve;
      Set<VMemArea> _vmas;
      PagingInternal *_pi;

      friend class Paging;
  };

  /**
   * \class Paging
   * \brief handle kernl space Address Space (unique in class Paging)
   */
  class Paging
  {
    public:
      enum PageFlags
      {
        READ        = 0x1,
        WRITE       = 0x2,
        EXEC        = 0x4,
        KERNEL      = 0x8,
        SHARED      = 0x10,
        ZONE_DMA    = 0x20,
        ZONE_KERNEL = 0x40,
        ZONE_HIGH   = 0x60
      };

      /**
       * \fn init
       * \brief init paging
       *
       * \param info multiboot header from bootloader
       *
       */
      static bool init(multiboot_info_t *info)
      {
        return _pi->init(info, kernelAD._vmas, kernelAD._kernelReserve);
      }

      /**
       * \fn newAD
       * \brief get a new user land address space
       *
       */
      static AddressSpace *newAD()
      {
        return new AddressSpace(_pi);
      }

      /**
       * kernel address space object
       */
      static KernelAddressSpace kernelAD;

    private:
      static PagingInternal *_pi;
  };
}

#endif /* !PAGING */
