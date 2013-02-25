/**
 * \file paging_handler.hh
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief Paging entry point for x86
 */

#ifndef PAGING_HANDLER
#define PAGING_HANDLER

#ifndef MIKRO64
/* i386 case */

// FIXME: prety stupid setting, should be cleverly set
#define KERNEL_LIMIT 512 * 1024 * 1024
#define KERNEL_OFFSET 3 * 1024 * 1024 * 1024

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

struct PageTableOperationsI386
{
  void pdt_init(void *pdt_addr);
  void pdt_change(void *pde_addr, void *paddr_pt, u16 rights);
  void pdt_delete(void *pde_addr)
  {
    Pde *pde = pde_addr;
    pde->p = 0;
  }
  unsigned int pdt_offset(void *vaddr)
  {
    return ((unsigned int) vaddr) >> 22;
  }

  void pt_init(void *pt_addr);
  void pt_change(void *pte_addr, void *paddr_page, u16 rights);
  void pt_delete(void *pte_addr, void *vaddr);
  {
    Pte *pte = pte_addr;
    pte->p = 0;
  }
  unsigned int pte_offset(void *vaddr);
  {
    return ((unsigned int) vaddr) >> 12;
  }

  unsigned int page_offset(void *vaddr);
  {
    return ((unsigned int) vaddr) & 0xFFF;
  }
};

class PageTableHandlerI386
  : public PageTableHandlerGeneric
{
  public:
    PageTableHandlerI386()
    {
      PageTableHandlerGeneric::PageTableHandlerGeneric(
          (void *) KERNEL_LIMIT, (void *) KERNEL_OFFSET);
    }

    virtual void *create();
    virtual void add(void *pd_addr, void *paddr, void *vaddr, char rights);
    virtual void change(void *pd_addr, char rights);
    virtual void attach_kernel(void *pd_addr);
    virtual void free(void *pd_addr, void *vaddr);

  private:
    PageTableOperationsI386 _ops;
};

#endif /* !MIKRO64 */

#endif /* !PAGING_HANDLER */
