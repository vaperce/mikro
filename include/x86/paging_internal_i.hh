/**
 * \file paging_internal_i.hh
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief Paging entry point for x86
 */

#ifndef PAGING_INTERNAL_I
#define PAGING_INTERNAL_I

#include <x86/paging_macro.hh>
#include <paging_internal.hh>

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
    unsigned addr : 10;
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
    unsigned addr : 10;
  };

  class PagingInternalI386
    : public PagingInternal
  {
    public:
      PagingInternalI386()
        : PagingInternal(KERNEL_AS_OFFSET)
      { }

      virtual bool init(multiboot_info_t *info);

    private:
      virtual void pageTables_create(void **vaddr, void **paddr);
      virtual void pageTables_add(void *pd_vaddr, void *paddr, void *vaddr,
          char rights, bool kernel);
      virtual void pageTables_change(void *pd_vaddr, char rights);
      virtual void pageTables_attachKernel(void *pd_vaddr);
      virtual void pageTables_free(void *pd_vaddr, void *vaddr);

      /* Page Directory functions */
      void pdt_change(void *pde_addr, void *paddr_pt, char rights);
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
      void pt_change(void *pte_addr, void *paddr_page, char rights);
      void pt_delete(void *pte_addr)
      {
        Pte *pte = (Pte *) pte_addr;
        pte->p = 0;
      }
      unsigned int pt_offset(void *vaddr)
      {
        return (((unsigned int) vaddr) >> 12) & 0x3FF;
      }

      /* Misc functions */
      PhysicalMemoryArea noOverlap(PhysicalMemoryArea &pma);
      bool addKernelMapping(PhysicalMemoryArea &pma, unsigned int rights,
          bool up);

      void *_kernel_pts_paddr[KERNEL_NR_PT];
  };

#endif /* !MIKRO64 */
}
#endif /* !PAGING_INTERNAL_I */
