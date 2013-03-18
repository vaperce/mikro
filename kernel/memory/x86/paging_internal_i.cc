/**
 * \file paging_internal_i.cc
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief Paging entry point for x86
 */

#include <allocator_internal.hh>
#include <cstring.hh>
#include <logger.hh>
#include <x86/paging_internal_i.hh>


extern void * _stext;
extern void * _etext;
extern void * _srodata;
extern void * _erodata;
extern void * _sdata;
extern void * _ebss;
extern void * _bootpdt;
extern void * _bootpt;
extern void * _extrapt;
extern void * _bootstack;

namespace mem
{

#ifndef MIKRO64
/* i386 case */

PagingInternalI386 pi;
PagingInternal *Paging::_pi = &pi;
KernelAddressSpace Paging::kernelAD(&pi);

bool PagingInternalI386::init(multiboot_info_t *info)
{
  /* STEP 1: move kernel somewhere better */
  KernelMapping kmap;
  if (!moveKernel(info, kmap))
    return false;


  /* STEP 2: init kernel allocator */
  kAllocator.startParameter(PHYS2VIRT(kmap.kAddr +
        (kmap.kSize - KERNEL_START_NR_PAGES * 0x1000)),
        PHYS2VIRT(kmap.kAddr + kmap.kSize - 1));
  kAllocator.init();


  /* STEP 3: init kernel physical areas */
  Set<PMemArea> startMapping;
  Set<PMemArea> physMask;
  unsigned long maxAddr;
  u32 nrPageRealDMA = 0;
  u32 nrPageRealNormal = 0;

  // Get reserved memory and maxAddr
  if (!reservedMemory(info, startMapping, maxAddr))
    return false;

  // Check if enough memory
  if (maxAddr < KERNEL_MIN_MEMORY)
    return false;

  // Init reserved allocator
  if (!_physAllocator._zoneReserved.init(startMapping))
    return false;

  // SMP init page
  if (!addStartKernelMapping(PMemArea((void *) KERNEL_SMP_PAGE, 1),
        PagingInternal::FREEABLE_DMA, startMapping))
      return false;
  nrPageRealDMA += 1;

  // Video memory pages
  if (!addStartKernelMapping(PMemArea((void *) KERNEL_VIDEO_MEM,
          KERNEL_VIDEO_MEM_SIZE >> 12),
        PagingInternal::UNFREEABLE, startMapping))
      return false;
  nrPageRealDMA += KERNEL_VIDEO_MEM_SIZE >> 12;

  // Kernel Binary + Data + Page tables
  if (!addStartKernelMapping(PMemArea((void *) KERNEL_LOAD_ADDR,
          (kmap.kSize >> 12) - KERNEL_START_NR_PAGES - MINRESERVED - 1),
        PagingInternal::UNFREEABLE, startMapping))
      return false;
  nrPageRealNormal += (kmap.kSize >> 12) - KERNEL_START_NR_PAGES - MINRESERVED
    - 1;

  // Kernel page directory
  if (!addStartKernelMapping(
        PMemArea((void *) (kmap.kAddr + (kmap.kSize -
              (KERNEL_START_NR_PAGES + MINRESERVED) * 0x1000) - 0x1000), 1),
        PagingInternal::FREEABLE_NORMAL, startMapping))
      return false;
  nrPageRealNormal += 1;

  // Stack
  /* FIXME:
   *  - [SECU] unmap pages before and after stack?
   *  - [SECU] random stack address?
   *  - Freeable?
   */
  if (!addStartKernelMapping(
        PMemArea((void *) (VIRT2PHYS((u32) &_bootstack) - 0x1000), 1),
        PagingInternal::UNFREEABLE, startMapping))
      return false;
  nrPageRealDMA += 1;

  // Reserved kernel pages
  VMemArea *memReserve = addStartKernelMapping(
      PMemArea((void *) (kmap.kAddr + (kmap.kSize -
            (KERNEL_START_NR_PAGES + MINRESERVED) * 0x1000)), MINRESERVED),
      PagingInternal::FREEABLE_NORMAL, startMapping);
  if (!memReserve)
      return false;
  nrPageRealNormal += MINRESERVED;

  // Start allocator kernel pages
  VMemArea *memStAlloc = addStartKernelMapping(
      PMemArea((void *) (kmap.kAddr + (kmap.kSize -
            KERNEL_START_NR_PAGES * 0x1000)), KERNEL_START_NR_PAGES),
      PagingInternal::FREEABLE_NORMAL, startMapping);
  if (!memStAlloc)
      return false;
  nrPageRealNormal += KERNEL_START_NR_PAGES;


  /* STEP 4: Init physical mapping */
  if (!reverseSet(startMapping, physMask, maxAddr))
    return false;

  if (!_physAllocator._zoneDMA.init(KERNEL_ZONE_DMA_START,
        KERNEL_ZONE_DMA_PAGES, nrPageRealDMA, physMask))
    return false;

  unsigned long start, nrPages;
  start = KERNEL_ZONE_NORMAL_START;
  nrPages = (maxAddr - start + 1) >> 12;

  if (!_physAllocator._zoneNormal.init(start, nrPages, nrPageRealNormal,
        physMask))
    return false;


  /* STEP 5: Set Kernel reserve */
  if (!kernelReserve.add(*memReserve))
    return false;


  /* STEP 6: Setting kernel allocator on normal mode */
  u32 nrPageUsed = kAllocator.pagingOK();


  /* STEP 7: Set additional Kernel reserve */
  if (!kernelReserve.add(*memStAlloc, nrPageUsed))
    return false;


  /* STEP 8: remove low memory mapping */
  pdt_delete((void *) (kmap.kAddr + kmap.kSize -
          (KERNEL_START_NR_PAGES + MINRESERVED) * 0x1000 - 0x1000));
  reloadCR3();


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
  {
    pde->addr = ((unsigned int) paddr_pt) >> 12;
    pde->p = 1;
  }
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
  {
    pte->addr = ((unsigned int) paddr_page) >> 12;
    pte->p = 1;
  }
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
    pte = (Pte *) _kernel_pts_vaddr[off_dir - (KERNEL_AS_BEGIN >> 22)];
    pte += off_tab;

    for (size_t i = 0; i < nrPages; i++)
    {
      pt_change((void *) pte, paddr, flags | Paging::KERNEL);

      paddr = (void *) ((u32) paddr + 0x1000);
      pte++;
      if (++off_tab == 0x400)
        pte = (Pte *) _kernel_pts_vaddr[++off_dir - (KERNEL_AS_BEGIN >> 22)];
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
    pte = (Pte *) _kernel_pts_vaddr[off_dir - (KERNEL_AS_BEGIN >> 22)];
    pte += off_tab;

    for (size_t i = 0; i < nrPages; i++)
    {
      pt_change((void *) pte, 0, rights | Paging::KERNEL);

      pte++;
      if (++off_tab == 0x400)
        pte = (Pte *) _kernel_pts_vaddr[++off_dir - (KERNEL_AS_BEGIN >> 22)];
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
    pdt_change((void *) pde,
        (void *) ((unsigned int) _kernel_pts_vaddr[i] - KERNEL_AS_BEGIN),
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
    pte = (Pte *) _kernel_pts_vaddr[off_dir - (KERNEL_AS_BEGIN >> 22)];
    pte += off_tab;

    for (size_t i = 0; i < nrPages; i++)
    {
      pt_delete((void *) pte);

      pte++;
      if (++off_tab == 0x400)
        pte = (Pte *) _kernel_pts_vaddr[++off_dir - (KERNEL_AS_BEGIN >> 22)];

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

bool PagingInternalI386::moveKernel(multiboot_info_t *info,
    KernelMapping &kmap)
{
  /*
   * KERNEL MAPPING
   * **************
   *
   * Begining at kmap.kAddr (fron low to high addresses):
   *  - Section .text
   *  - Section .rodata
   *  - Section .data
   *  - Section .bss
   *  - Kernel page tables
   *  - Kernel (temporary) page directory
   *  - Kernel reserve start pages
   *  - Start allocator pages
   *
   * Other mapped things:
   *  - Boot stack in place
   *  - SMP page
   *  - Video memory
   *  - Low mapping for multiboot data access is preserved
   */

  /* compute and find where to put kernel in memory */
  u32 textSize = ((unsigned int) &_etext - (unsigned int) &_stext + 1);
  u32 textSizeAligned = textSize + (0x1000 - (textSize & 0xFFF));
  u32 rodataSize = ((unsigned int) &_erodata - (unsigned int) &_srodata + 1);
  u32 rodataSizeAligned = rodataSize + (0x1000 - (rodataSize & 0xFFF));
  u32 dataSize = ((unsigned int) &_ebss - (unsigned int) &_sdata + 1);
  u32 dataSizeAligned = dataSize + (0x1000 - (dataSize & 0xFFF));

  u32 kbinsize = textSizeAligned + rodataSizeAligned + dataSizeAligned;

  kmap.kSize = kbinsize;
  kmap.kSize += KERNEL_NR_PT * 0x1000; // Kernel Page Tables
  kmap.kSize += 0x1000; // Kernel Page Directory
  kmap.kSize += MINRESERVED * 0x1000; // Minimal reserved pages
  kmap.kSize += KERNEL_START_NR_PAGES * 0x1000; // Start allocator pages

  kmap.kAddr = (u32) bestArea(info, KERNEL_ZONE_NORMAL_START, kmap.kSize);
  if (!kmap.kAddr)
    return false;

  /* add page table to map the final location */
  Pte *pte = (Pte *) VIRT2PHYS((u32) &_extrapt);
  u32 paddr = kmap.kAddr;
  for (u32 i = 0; i < 0x400; i++)
  {
    if (i < (kmap.kSize >> 12))
    {
      pt_change((void *) pte, (void *) paddr, Paging::READ | Paging::WRITE |
          Paging::KERNEL);

      paddr += 0x1000;
    }
    else
      pt_delete((void *) pte);

    pte++;
  }

  Pde *pde = (Pde *) &_bootpdt;
  pde += pdt_offset((void *) KERNEL_COPY_VADDR);
  pdt_change((void *) pde, (void *) VIRT2PHYS((u32) &_extrapt), Paging::READ |
      Paging::WRITE | Paging::KERNEL);

  /* copy kernel */
  u32 dest = KERNEL_COPY_VADDR;

  memcpy((void *) dest, &_stext, textSize);
  dest += textSizeAligned;

  memcpy((void *) dest, &_srodata, rodataSize);
  dest += rodataSizeAligned;

  memcpy((void *) dest, &_sdata, dataSize);
  dest += dataSizeAligned;

  /* init pts */
  u32 pt_paddr = (u32) kmap.kAddr + kbinsize;
  u32 pt_vaddr = KERNEL_AS_BEGIN + KERNEL_LOAD_ADDR + kbinsize;

  u32 pdt_vaddr = dest + KERNEL_NR_PT * 0x1000;
  // Add low mem start mapping
  pdt_change((void *) pdt_vaddr, (void *) VIRT2PHYS((u32) &_bootpt),
      Paging::READ | Paging::KERNEL);

  u32 *nullPde = (u32 *) pdt_vaddr;
  nullPde++;
  for (u32 i = 1; i < (KERNEL_AS_BEGIN >> 22); i++, nullPde++)
    *nullPde = 0;

  pde = (Pde *) nullPde;
  for (u32 i = 0; i < KERNEL_NR_PT; i++)
  {
    clearPage((void *) dest);

    pdt_change((void *) pde, (void *) pt_paddr, Paging::READ | Paging::WRITE |
        Paging::EXEC | Paging::KERNEL);

    _kernel_pts_vaddr[i] = (void *) pt_vaddr;

    pde++;
    pt_paddr += 0x1000;
    pt_vaddr += 0x1000;
    dest += 0x1000;
  }

  /* init pt entries for kernel mapping */
  pte = (Pte *) (KERNEL_COPY_VADDR + kbinsize);
  pte += KERNEL_LOAD_ADDR >> 12;
  u32 page_paddr = (u32) kmap.kAddr;
  for (u32 i = 0; i < (kmap.kSize >> 12); i++)
  {
    if (i < (textSizeAligned >> 12))
      pt_change((void *) pte, (void *) page_paddr, Paging::READ |
          Paging::EXEC | Paging::KERNEL);
    else if (i < ((textSizeAligned + rodataSizeAligned) >> 12))
      pt_change((void *) pte, (void *) page_paddr, Paging::READ |
          Paging::KERNEL);
    else
      pt_change((void *) pte, (void *) page_paddr, Paging::READ |
          Paging::WRITE | Paging::KERNEL);

    page_paddr += 0x1000;
    pte++;
  }

  /* add stack mapping */
  pte = (Pte *) (KERNEL_COPY_VADDR + kbinsize);
  pte += (VIRT2PHYS((u32) &_bootstack) >> 12) - 1;
  pt_change((void *) pte, (void *) (VIRT2PHYS((u32) &_bootstack) - 1),
      Paging::READ | Paging::WRITE | Paging::KERNEL);

  /* add SMP page mapping */
  pte = (Pte *) (KERNEL_COPY_VADDR + kbinsize);
  pte += KERNEL_SMP_PAGE >> 12;
  pt_change((void *) pte, (void *) KERNEL_SMP_PAGE, Paging::READ |
      Paging::WRITE | Paging::EXEC | Paging::KERNEL);

  /* add video memory mapping */
  pte = (Pte *) (KERNEL_COPY_VADDR + kbinsize);
  pte += KERNEL_VIDEO_MEM >> 12;
  page_paddr = KERNEL_VIDEO_MEM;
  for (u32 i = 0; i < (KERNEL_VIDEO_MEM_SIZE >> 12); i++)
  {
    pt_change((void *) pte, (void *) page_paddr, Paging::READ | Paging::WRITE |
        Paging::KERNEL);

    pte++;
    page_paddr += 0x1000;
  }

  /* load new page directory */
  u32 pdt_paddr = (u32) kmap.kAddr + kbinsize + KERNEL_NR_PT * 0x1000;
  __asm__ __volatile__ (
    "mov %%eax, %%cr3 \n"
  :
  : "a" (pdt_paddr)
  : "eax"
  );

  return true;
}

#endif /* !MIKRO64 */

}
