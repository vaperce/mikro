/**
 * \file paging_internal_i.cc
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief Paging entry point for x86
 */

#include <logger.hh>
#include <x86/paging_internal_i.hh>
#include <allocator_internal.hh>

namespace mem
{

#ifndef MIKRO64
/* i386 case */

PagingInternalI386 pi;
PagingInternal *Paging::_pi = &pi;
KernelAddressSpace Paging::kernelAD(&pi);


bool PagingInternalI386::init(multiboot_info_t *info)
{
  // FIXME: move kernel code and bss to KERNEL zone (current DMA)?

  /* STEP 1: init kernel allocator */
  dsp::kout << "STEP 1\n";

  // Check max address for start allocator
  unsigned long maxStartAddr = maxStartAlloc(info, KERNEL_FREE_START);
  if (!maxStartAddr)
    return false;

  if (maxStartAddr > KERNEL_FREE_END)
    maxStartAddr = KERNEL_FREE_END;

  // Init start allocator
  kAllocator.startParameter(KERNEL_FREE_START + KERNEL_AS_BEGIN,
      maxStartAddr + KERNEL_AS_BEGIN);
  kAllocator.init();


  /* STEP 2: init kernel physical areas */
  dsp::kout << "STEP 2 " << dsp::hex << maxStartAddr;
  Set<PMemArea> startMapping;
  Set<PMemArea> physMask;
  unsigned long maxAddr;
  unsigned long nrPageRealDMA = 0;

  // Init reserved memory
  dsp::kout << "STEP 2.1\n";
  if (!reservedMemory(info, startMapping, maxAddr))
    return false;

  // Check if enough memory
  dsp::kout << "STEP 2.2 " << dsp::hex << maxAddr << "\n";
  if (maxAddr < KERNEL_MIN_MEMORY)
    return false;

  // Below Kernel Adresses
  dsp::kout << "STEP 2.3\n";
  VMemArea *memDown = addStartKernelMapping(PMemArea((void *) 0,
        (void *) ((char*) KERNEL_LOAD_ADDR - 1)),
      Paging::READ | Paging::WRITE, true, startMapping, kernelVMAS);
  if (!memDown)
      return false;
  nrPageRealDMA += KERNEL_LOAD_ADDR >> 12;

  // Kernel Binary
  /*
   * TODO: Set pages rights according to elf sections
   *  Current situation: Everything is mapped RW so we cannot check if Kernel
   *                     code is rewritten at runtime
   *  Issue: missing section information
   */
  dsp::kout << "STEP 2.4\n";
  if (!addStartKernelMapping(PMemArea((void *) KERNEL_LOAD_ADDR,
          KERNEL_SIZE >> 12), Paging::READ | Paging::WRITE | Paging::EXEC,
        false, startMapping, kernelVMAS))
      return false;

  // PDT & PT
  dsp::kout << "STEP 2.4\n";
  if (!addStartKernelMapping(PMemArea((void *) KERNEL_PDT_PADDR, 1),
        Paging::READ | Paging::WRITE, true, startMapping, kernelVMAS))
      return false;
  nrPageRealDMA += 1;


  dsp::kout << "STEP 2.5\n";
  if (!addStartKernelMapping(PMemArea((void *) KERNEL_PT_PADDR, 1),
        Paging::READ | Paging::WRITE, false, startMapping, kernelVMAS))
      return false;

  // Stack
  /* FIXME:
   *  - [SECU] unmap pages before and after stack?
   *  - [SECU] random stack address?
   */
  dsp::kout << "STEP 2.6\n";
  if (!addStartKernelMapping(PMemArea((void *) KERNEL_STACKP_PADDR, 1),
        Paging::READ | Paging::WRITE, false, startMapping, kernelVMAS))
      return false;

  // Upper Kernel Addresses
  dsp::kout << "STEP 2.7\n";
  VMemArea *memUp = addStartKernelMapping(PMemArea((void *) KERNEL_FREE_START,
        (void *) maxStartAddr), Paging::READ | Paging::WRITE, true,
      startMapping, kernelVMAS);
  if (!memUp)
      return false;
  nrPageRealDMA += (maxStartAddr + 1) >> 12;


  /* STEP 3: Init physical mapping */
  dsp::kout << "STEP 3\n";
  if (!reverseSet(startMapping, physMask, maxAddr))
    return false;

  if (!_physAllocator._zoneDMA.init(KERNEL_ZONE_DMA_START,
        KERNEL_ZONE_DMA_PAGES, nrPageRealDMA, physMask))
    return false;

  unsigned long start, nrPages;
  start = KERNEL_ZONE_KERNEL_START;
  nrPages = KERNEL_ZONE_KERNEL_PAGES;

  if (start + (nrPages << 12) - 1 > maxAddr)
    nrPages = (maxAddr + 1) >> 12;

  if (!_physAllocator._zoneKernel.init(start, nrPages, 0, physMask))
    return false;

  start = KERNEL_ZONE_HIGH_START;
  if (start < maxAddr)
  {
    nrPages = (maxAddr - start + 1) >> 12;

    if (!_physAllocator._zoneHigh.init(start, nrPages, 0, physMask))
      return false;
  }


  /* STEP 4: Set first Kernel reserve */
  dsp::kout << "STEP 4\n";
  if (!kernelReserve.add(*memDown, KERNEL_NR_PT - 1))
    return false;


  /* STEP 5: Setting kernel allocator on normal mode */
  dsp::kout << "STEP 5\n";
  unsigned nrPageUsed = kAllocator.pagingOK();


  /* STEP 6: Init pdt for kernel */
  dsp::kout << "STEP 6\n";
  char *pt_page = (char *) KERNEL_FREE_START + nrPageUsed * 0x1000;
  Pde *pde = (Pde *) KERNEL_PDT_PADDR;
  pde += (KERNEL_AS_BEGIN >> 22) + 1;
  _kernel_pts_paddr[0] = (void *) KERNEL_PT_PADDR;

  for (u32 i = 1; i < KERNEL_NR_PT; i++)
  {
    clearPage((void *) pt_page);
    pdt_change((void *) pde, (void *) pt_page, Paging::READ | Paging::WRITE |
        Paging::KERNEL);

    _kernel_pts_paddr[i] = (void *) pt_page;

    pde++;
    pt_page += 0x1000;
  }

  // Remove start mapping
  pdt_delete((void *) KERNEL_PDT_PADDR);
  reloadCR3();


  /* STEP 7: Set second Kernel reserve */
  dsp::kout << "STEP 7\n";
  if (!kernelReserve.add(*memUp, nrPageUsed))
    return false;

  // PAGING IS INITIATED ENJOY :)
  return true;
}

void PagingInternalI386::pdt_change(void *pde_addr, void *paddr_pt,
    u16 rights)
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
    u16 rights)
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
  // TODO: review
  (void)vaddr;
  (void)paddr;

  /*
  PMemArea *pma = getFreePMA(1, Paging::ZONE_HIGH);

  *paddr = pma->begin();
  *vaddr = kernelAD.mapInAD(pma->begin());
  *vaddr = 0;

  clearPage(pma->begin());
  */
}

void PagingInternalI386::pageTables_add(void *pd_vaddr, void *paddr,
    void *vaddr, size_t nrPages, u16 flags, bool kernel)
{
  unsigned int off_dir = pdt_offset(vaddr);
  unsigned int off_tab = pt_offset(vaddr);
  Pte *pte;

  if (kernel)
  {
    Assert::True(off_dir < (KERNEL_AS_BEGIN >> 22));
    pte = (Pte *) _kernel_pts_paddr[off_dir - (KERNEL_AS_BEGIN >> 22)];
    pte += off_tab;

    for (size_t i = 0; i < nrPages; i++)
    {
      pt_change((void *) pte, paddr, flags | Paging::KERNEL);

      paddr = (void *) ((u32) paddr + 0x1000);
      pte++;
      if (++off_tab == 0x400)
        pte = (Pte *) _kernel_pts_paddr[++off_dir - (KERNEL_AS_BEGIN >> 22)];
    }
  }
  else
  {
    Pde *pde = (Pde *) pd_vaddr;
    pde += off_dir;

    if (pde->p)
    {
      pdt_change((void *) pde, 0, flags);

      pte = (Pte *) (pde->addr << 12);
      //kernelAD.mapInAD((void *) pte);
      pte += off_tab;
      pt_change((void *) pte, paddr, flags);
      //kernelAD.leaveMapInAD((void *) pte);
    }
    else
    {
      //PMemArea *pma = getFreePMA(1, kernel);
      //void *newPage = kernelAD.mapInAD(pma->begin());
      void *newPage = 0;
      // TODO: check return cleverly if needed

      clearPage(newPage);
      pte = (Pte *) newPage;
      pte += off_tab;
      pt_change(pte, paddr, flags);
      //kernelAD.leaveMapInAD((void *) pte);
    }
  }
}

void PagingInternalI386::pageTables_change(void *pd_vaddr, void *vaddr,
    size_t nrPages, u16 rights, bool kernel)
{
  unsigned int off_dir = pdt_offset(vaddr);
  unsigned int off_tab = pt_offset(vaddr);
  Pte *pte;

  if (kernel)
  {
    Assert::True(off_dir < (KERNEL_AS_BEGIN >> 22));
    pte = (Pte *) _kernel_pts_paddr[off_dir - (KERNEL_AS_BEGIN >> 22)];
    pte += off_tab;

    for (size_t i = 0; i < nrPages; i++)
    {
      pt_change((void *) pte, 0, rights | Paging::KERNEL);

      pte++;
      if (++off_tab == 0x400)
        pte = (Pte *) _kernel_pts_paddr[++off_dir - (KERNEL_AS_BEGIN >> 22)];
    }
  }
  else
  {
    Pde *pde = (Pde *) pd_vaddr;
    pde += off_dir;

    if (pde->p)
    {
      pdt_change((void *) pde, 0, rights);

      pte = (Pte *) (pde->addr << 12);
      //kernelAD.mapInAD((void *) pte);
      pte += off_tab;
      pt_change((void *) pte, 0, rights);
      //kernelAD.leaveMapInAD((void *) pte);
    }
  }
}

void PagingInternalI386::pageTables_attachKernel(void *pd_vaddr)
{
  Pde *pde = (Pde *) pd_vaddr + (KERNEL_AS_BEGIN >> 22);
  for (u32 i = 0; i < KERNEL_NR_PT; i++)
  {
    pdt_change((void *) pde, (void *) _kernel_pts_paddr[i],
        Paging::READ | Paging::WRITE | Paging::KERNEL);

    pde++;
  }
}

void PagingInternalI386::pageTables_free(void *pd_vaddr, void *vaddr,
    size_t nrPages, bool kernel)
{
  unsigned int off_dir = pdt_offset(vaddr);
  unsigned int off_tab = pt_offset(vaddr);
  Pte *pte;

  if (kernel)
  {
    Assert::True(off_dir < (KERNEL_AS_BEGIN >> 22));
    pte = (Pte *) _kernel_pts_paddr[off_dir - (KERNEL_AS_BEGIN >> 22)];
    pte += off_tab;

    for (size_t i = 0; i < nrPages; i++)
    {
      pt_delete((void *) pte);

      pte++;
      if (++off_tab == 0x400)
        pte = (Pte *) _kernel_pts_paddr[++off_dir - (KERNEL_AS_BEGIN >> 22)];

      invalidate(vaddr);
      vaddr = (void *) ((u32) vaddr + 0x1000);
    }
  }
  else
  {
    Pde *pde = (Pde *) pd_vaddr;
    pde += off_dir;

    if (pde->p)
    {
      pte = (Pte *) (pde->addr << 12);
      //kernelAD.mapInAD((void *) pte);
      //pte += off_tab;
      pt_delete((void *) pte);
      //kernelAD.leaveMapInAD((void *) pte);

      pdt_delete((void *) pde);
    }
  }

}

void PagingInternalI386::reloadCR3()
{
  __asm__ __volatile__ (
    "mov %%cr3, %%eax \n"
    "mov %%eax, %%cr3 \n"
  :
  :
  : "eax"
  );
}

void PagingInternalI386::invalidate(void *area)
{
  __asm__ __volatile__ (
    "invlpg (%0) \n"
  :
  : "r" (area)
  :
  );
}

#endif /* !MIKRO64 */

}
