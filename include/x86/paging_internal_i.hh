/**
 * \file paging_internal_i.hh
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief Paging entry point for x86
 */

#ifndef PAGING_INTERNAL_I
#define PAGING_INTERNAL_I

#include <x86/paging_macro.hh>
#include <paging.hh>

namespace mem
{

#ifndef MIKRO64
/* i386 case */

  struct Pde
  {
    unsigned p    : 1;
    unsigned rw   : 1;
    unsigned us   : 1;
    unsigned pwt  : 1;
    unsigned pcd  : 1;
    unsigned a    : 1;
    unsigned ign1 : 1;
    unsigned bit7 : 1;
    unsigned ign2 : 4;
    unsigned addr : 20;
  };

  struct Pte
  {
    unsigned p    : 1;
    unsigned rw   : 1;
    unsigned us   : 1;
    unsigned pwt  : 1;
    unsigned pcd  : 1;
    unsigned a    : 1;
    unsigned d    : 1;
    unsigned pat  : 1;
    unsigned g    : 1;
    unsigned ign  : 3;
    unsigned addr : 20;
  };

  struct KernelMapping
  {
    u32 paddr;
    u32 binSize;
    u32 dataSize;
  };

  class PagingInternalI386
    : public PagingInternal
  {
    public:
      PagingInternalI386()
        : PagingInternal(KERNEL_AS_BEGIN, KERNEL_AS_END, USER_AS_BEGIN,
            USER_AS_END)
      { }

      virtual bool init(multiboot_info_t *info);

      /* Kernel page table management */
      virtual void pageTablesKernel_add(void *paddr, void *vaddr,
          size_t nrPages, u16 flags);
      virtual void pageTablesKernel_change(void *vaddr, size_t nrPages,
          u16 rights);
      virtual void pageTablesKernel_free(void *vaddr, size_t nrPages);

      /* User page table management */
      virtual bool pageTables_create(void **vaddr, void **paddr);
      virtual bool pageTables_add(void *pd_vaddr, void *paddr, void *vaddr,
          size_t nrPages, u16 flags);
      virtual bool pageTables_change(void *pd_vaddr, void *vaddr,
          size_t nrPages, u16 rights);
      virtual bool pageTables_attachKernel(void *pd_vaddr);
      virtual bool pageTables_free(void *pd_vaddr, void *vaddr,
          size_t nrPages);

    private:
      /* Page Directory functions */
      void pdt_change(void *pde_addr, void *paddr_pt, u16 rights);
      void pdt_delete(void *pde_addr)
      {
        Pde *pde = (Pde *) pde_addr;
        pde->p = 0;
      }
      unsigned int pdt_offset(void *vaddr)
      {
        return ((unsigned int) vaddr) >> 22;
      }

      /* Page Table functions */
      void pt_change(void *pte_addr, void *paddr_page, u16 rights);
      void pt_delete(void *pte_addr)
      {
        Pte *pte = (Pte *) pte_addr;
        pte->p = 0;
      }
      unsigned int pt_offset(void *vaddr)
      {
        return (((unsigned int) vaddr) >> 12) & 0x3FF;
      }

      /* Control functions */
      void reloadCR3();
      void invalidate(void *area);

      // Kernel move function
      bool moveKernel(multiboot_info_t *info, KernelMapping &kmap);

      u32 _kernel_pts_paddr;
      u32 _kernel_pts_vaddr;
  };

#endif /* !MIKRO64 */
}
#endif /* !PAGING_INTERNAL_I */
