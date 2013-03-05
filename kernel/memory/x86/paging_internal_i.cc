/**
 * \file paging_internal_i.cc
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief Paging entry point for x86
 */

#include <display_manager.hh>
#include <x86/paging_internal_i.hh>
#include <allocator_internal.hh>

namespace mem
{

#ifndef MIKRO64
/* i386 case */

bool PagingInternalI386::init(multiboot_info_t *info)
{
  /* STEP 1: init kernel allocator */
  kAllocator.startParameter(KERNEL_FREE_START, KERNEL_FREE_END);
  kAllocator.init();

  /* STEP 2: init kernel physical areas */
  // Set kernel PDT
  kernelAD._paddr_pdt = (void *) KERNEL_PDT_PADDR;

  // Set reserved zones
  multiboot_memory_map_t *map_entry =
    (multiboot_memory_map_t *) info->mmap_addr;
  u32 nr_entries = info->mmap_length / sizeof (struct multiboot_mmap_entry)

  if (!nr_enrties || (info->flags & MULTIBOOT_INFO_MEM_MAP))
    return false;

  Pair<Set<PhysicalMemoryArea>::Iterator, bool> ins_res;
  for (unsigned int i = 0; i < nr_entries; i++)
  {
    if (map_entry->type != MULTIBOOT_MEMORY_AVAILABLE)
    {
      ins_res = _pmas.insert(PhysicalMemoryArea((void *) map_entry->addr,
            ((map_entry->len - 1) >> 12) + 1));

      if (ins_res == _pmas.end())
        return false;

      (*ins_res.first).setFlag(PhysicalMemoryArea::RESERVED);
    }

    map_enrty++;
  }

  // Addresses before kernel
  // FIXME: first 16MB => ISA or not ISA?
  if (!addKernelMapping(noOverlap(PhysicalMemoryArea((void *) 0,
            (void *) ((char*) KERNEL_LOAD_ADDR - 1))),
        Paging::READ | Paging::WRITE | Paging::KERNEL, false))
      return false;

  // Kernel Binary
  /*
   * TODO: Set pages rights according to elf sections
   *  Current situation: Everything is mapped RW so we cannot check if Kernel
   *                     code is rewritten at runtime
   *  Issue: missing section information
   */
  if (!addKernelMapping(PhysicalMemoryArea((void *) KERNEL_LOAD_ADDR,
          KERNEL_SIZE >> 12),
        Paging::READ | Paging::WRITE | Paging::EXEC | Paging::KERNEL, true))
      return false;

  // PDT & PT
  if (!addKernelMapping(PhysicalMemoryArea((void *) KERNEL_PDT_PADDR, 1),
        Paging::READ | Paging::WRITE | Paging::KERNEL, true))
      return false;

  if (!addKernelMapping(PhysicalMemoryArea((void *) KERNEL_PT_PADDR, 1),
        Paging::READ | Paging::WRITE | Paging::KERNEL, true))
      return false;

  // Stack
  /* FIXME:
   *  - [SECU] unmap pages before and after stack?
   *  - [SECU] random stack address?
   */
  if (!addKernelMapping(PhysicalMemoryArea((void *) KERNEL_STACKP_PADDR, 1),
        Paging::READ | Paging::WRITE | Paging::KERNEL, true))
      return false;


  /* STEP 4: Setting kernel allocator on normal mode */
  unsigned nrPageUsed = kAllocator.pagingOK();


  /* STEP 5: Add upper kernel zone */
  unsigned long freeAddr = KERNEL_FREE_START;
  for (unsigned int i = 0; i < nrPageUsed; i++)
  {
      if (!addKernelMapping(PhysicalMemoryArea(
              virt2phys((void *) freeAddr), 1),
            Paging::READ | Paging::WRITE | Paging::KERNEL, true))
        return false;

    freeAddr += 0x1000;
  }

  if (!addKernelMapping(PhysicalMemoryArea(noOverlap(
            virt2phys((void *) freeAddr),
            virt2phys((void *) KERNEL_FREE_END))),
        Paging::READ | Paging::WRITE | Paging::KERNEL, false))
    return false;

  /* STEP 6: Init all pt for kernel */
  PhysicalMemoryArea *pts = getFreePMA(KERNEL_NR_PT - 1, true);
  // TODO: check return cleverly if needed
  char *pt_page = pts->begin();
  Pde *pde = (Pde *) KERNEL_PDT_PADDR + (KERNEL_AS_OFFSET >> 22) + 1;
  _kernel_pts_paddr[0] = (void *) KERNEL_PDT_PADDR;

  for (u32 i = 1; i < KERNEL_NR_PT; i++)
  {
    pageClear((void *) pt_page);
    pdt_change((void *) pde, (void *) pt_page, Paging::READ | Paging::WRITE |
        Paging::KERNEL);

    _kernel_pts_paddr[i] = (void *) pt_page;

    pde++;
    pt_page += 0x1000;
  }

  // PAGING IS INITIATED ENJOY :)
  return true;
}

void PagingInternalI386::pdt_change(void *pde_addr, void *paddr_pt,
    char rights)
{
  Pde *pde = (Pde *) pde_addr;

  if (rights & Paging::KERNEL)
  {
    if (rights & Paging::WRITE)
      pde->rw = 1;
    else
      pde->rw = 0;

    pde->us = 0;
  }
  else
  {
    pde->us = 1;

    if (rights & Paging::WRITE)
      pde->rw = 1;
    else
      pde->rw = 0;
  }

  // FIXME: check this
  pde->pwt = 0;
  pde->pcd = 0;
  pde->a = 0;

  // bit 7 for 4K pages
  pde->bit7 = 0;
  if (paddr_pt)
    pde->addr = ((unsigned int) paddr_pt) >> 12;
}

void PagingInternalI386::pt_change(void *pte_addr, void *paddr_page,
    char rights)
{
  Pte *pte = (Pte *) pte_addr;

  if (rights & Paging::KERNEL)
  {
    if (rights & Paging::WRITE)
      pte->rw = 1;
    else
      pte->rw = 0;

    pte->us = 0;
  }
  else
  {
    pte->us = 1;

    if (rights & Paging::WRITE)
      pte->rw = 1;
    else
      pte->rw = 0;
  }

  // FIXME: check this
  pte->pwt = 0;
  pte->pcd = 0;
  pte->a = 0;
  pte->d = 0;
  pte->pat = 0;
  pte->g = 0;

  if (paddr_page)
    pte->addr = ((unsigned int) paddr_page) >> 12;
}

void PagingInternalI386::pageTables_create(void **vaddr, void **paddr)
{
  PhysicalMemoryArea *pma = getFreePMA(1, true);
  // TODO: check return cleverly if needed

  *paddr = pma->begin();
  *vaddr = kernelAD.mapInAD(pma->begin());

  pageClear(pma->begin());
  return pma->begin();
}

void PagingInternalI386::pageTables_add(void *pd_vaddr, void *paddr,
    void *vaddr, char rights, bool kernel)
{
  unsigned int off_dir = pdt_offset(vaddr);
  unsigned int off_tab = pte_offset(vaddr);

  Pde *pde = (Pde *) pd_addr;
  pde += off_dir;
  Pte *pt;

  if (pde->p)
  {
    pdt_change((void *) pde, 0, rights);

    pte = (Pte *) (pde->addr << 12);
    kernelAD.mapInAD((void *) pte);
    pte += off_tab;
    pt_change((void *) pte, paddr, rights);
    kernelAD.leaveMapInAD((void *) pte);
  }
  else
  {
    PhysicalMemoryArea *pma = getFreePMA(1, kernel);
    void *newPage = kernelAD.mapInAD(pma->begin());
    // TODO: check return cleverly if needed

    pageClear(newPage);
    pte = (Pte *) newPage;
    pte += off_tab;
    pt_change(pte, paddr, rights);
    kernelAD.leaveMapInAD((void *) pte);
  }
}

void PagingInternalI386::pageTables_change(void *pd_vaddr, char rights)
{
  unsigned int off_dir = pdt_offset(vaddr);
  unsigned int off_tab = pte_offset(vaddr);

  Pde *pde = (Pde *) pd_addr;
  pde += off_dir;
  Pte *pt;

  if (pde->p)
  {
    pdt_change((void *) pde, 0, rights);

    pte = (Pte *) (pde->addr << 12);
    kernelAD.mapInAD((void *) pte);
    pte += off_tab;
    pt_change((void *) pte, 0, rights);
    kernelAD.leaveMapInAD((void *) pte);
  }
}

void PagingInternalI386::pageTables_attachKernel(void *pd_vaddr, char rights)
{
  Pde *pde = (Pde *) pd_vaddr + (KERNEL_AS_OFFSET >> 22);
  for (u32 i = 0; i < KERNEL_NR_PT; i++)
  {
    pdt_change((void *) pde, (void *) _kernel_pts_paddr[i],
        Paging::READ | Paging::WRITE | Paging::KERNEL);

    pde++;
  }
}

void PagingInternalI386::pageTables_free(void *pd_vaddr, void *vaddr)
{
  Pde *pde = (Pde *) pd_addr;
  pde += off_dir;
  Pte *pt;

  if (pde->p)
  {
    pte = (Pte *) (pde->addr << 12);
    kernelAD.mapInAD((void *) pte);
    pte += off_tab;
    pt_delete((void *) pte);
    kernelAD.leaveMapInAD((void *) pte);

    pdt_delete((void *) pde);
  }
}

PhysicalMemoryArea PagingInternalI386::noOverlap(PhysicalMemoryArea &pma)
{
  // FIXME: unmap overlapping mem should be a good idea!

  void *begin = pma.begin();
  void *end = pma.end();

  for(Set<PhysicalMemoryArea>::Iterator it = _pmas.begin(); it != _pmas.end();
      it++)
  {
    if ((*it).getFlag(PhysicalMemoryArea::RESERVED))
    {
      if (pma.begin() >= (*it).begin() && pma.begin() < (*it).end())
        begin = (void *) ((char *) ( *it).end() + 1);

      if (pma.end() >= (*it).begin() && pma.end() < (*it).end())
        end = (void *) ((char *) ( *it).begin() - 1);
    }
  }

  return PhysicalMemoryArea(begin, end);
}

bool PagingInternalI386::addKernelMapping(PhysicalMemoryArea &pma,
    unsigned int rights, bool up)
{
  Pair<Set<PhysicalMemoryArea>::Iterator, bool> ins_res_p;
  Pair<Set<VirtualMemoryArea>::Iterator, bool> ins_res_v;

  ins_res_p = _pmas.insert(PhysicalMemoryArea::KERNEL);

  if (ins_res_p == _pmas.end())
    return false;

  (*ins_res_p.first).setFlag(flags);

  if (up)
    (*ins_res_p.first).up();
  else if (!_kernel_free.push_front(*ins_res_p.first))
    return false;


  ins_res_v = kernelAD._vmas.insert(VirtualMemoryArea(
        phys2virt(pma.begin()), phys2virt(pma.end())));

  if (ins_res_v == kernelAD._vmas.end())
    return false;

  (*ins_res_v.first).setFlag(rights);

  return true;
}

#endif /* !MIKRO64 */

}
