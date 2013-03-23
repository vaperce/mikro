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
KernelAddressSpace kernelAD(&pi);

bool PagingInternalI386::init(multiboot_info_t *info)
{
  /* STEP 1: move kernel somewhere better */
  KernelMapping kmap;
  if (!moveKernel(info, kmap))
    return false;

  /* STEP 2: init kernel allocator */
  kAllocator.startParameter(
      PHYS2VIRT(KERNEL_VIDEO_MEM + KERNEL_VIDEO_MEM_SIZE +
        kmap.dataSize - KERNEL_START_NR_PAGES * 0x1000),
      PHYS2VIRT(KERNEL_VIDEO_MEM + KERNEL_VIDEO_MEM_SIZE + kmap.dataSize - 1));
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
  /*if (!_physAllocator._zoneReserved.init(startMapping))
    return false;*/

  // SMP init page
  if (!addStartKernelMapping(PMemArea((void *) KERNEL_SMP_PAGE, 1),
        PagingInternal::FREEABLE, startMapping))
      return false;
  nrPageRealDMA += 1;

  // Video memory pages
  if (!addStartKernelMapping(PMemArea((void *) KERNEL_VIDEO_MEM,
          KERNEL_VIDEO_MEM_SIZE >> 12),
        PagingInternal::UNFREEABLE, startMapping))
      return false;
  nrPageRealDMA += KERNEL_VIDEO_MEM_SIZE >> 12;

  // Kernel Binary + Data
  if (!addStartKernelMapping(PMemArea((void *) kmap.paddr, kmap.binSize >> 12),
        PagingInternal::UNFREEABLE, startMapping, (unsigned long) &_stext))
      return false;
  nrPageRealNormal += (kmap.binSize >> 12);

  // Kernel page tables
  if (!addStartKernelMapping(
        PMemArea((void *) (kmap.paddr + kmap.binSize), KERNEL_NR_PT),
        PagingInternal::UNFREEABLE, startMapping, PHYS2VIRT(KERNEL_VIDEO_MEM +
        KERNEL_VIDEO_MEM_SIZE)))
      return false;
  nrPageRealNormal += KERNEL_NR_PT;

  // Kernel page directory
  if (!addStartKernelMapping(
        PMemArea((void *) (kmap.paddr + kmap.binSize + KERNEL_NR_PT * 0x1000),
            1), PagingInternal::FREEABLE, startMapping,
          PHYS2VIRT(KERNEL_VIDEO_MEM + KERNEL_VIDEO_MEM_SIZE +
            KERNEL_NR_PT * 0x1000)))
      return false;
  nrPageRealNormal += 1;

  // Stack
  // FIXME: Freeable?
  if (!addStartKernelMapping(
        PMemArea((void *) (VIRT2PHYS((u32) &_bootstack) - 0x2000), 2),
        PagingInternal::UNFREEABLE, startMapping))
      return false;
  nrPageRealDMA += 1;

  // Reserved kernel pages
  if(!addStartKernelMapping(
      PMemArea((void *) (kmap.paddr + kmap.binSize + kmap.dataSize -
          (MINRESERVED + KERNEL_START_NR_PAGES) * 0x1000), MINRESERVED),
      PagingInternal::FREEABLE | PagingInternal::ONEPAGE, startMapping,
      PHYS2VIRT(KERNEL_VIDEO_MEM + KERNEL_VIDEO_MEM_SIZE +
        KERNEL_NR_PT * 0x1000 + 0x1000)))
      return false;
  nrPageRealNormal += MINRESERVED;

  // Start allocator kernel pages
  if (!addStartKernelMapping(
      PMemArea((void *) (kmap.paddr + kmap.binSize + kmap.dataSize -
          KERNEL_START_NR_PAGES * 0x1000), KERNEL_START_NR_PAGES),
      PagingInternal::FREEABLE | PagingInternal::ONEPAGE, startMapping,
      PHYS2VIRT(KERNEL_VIDEO_MEM + KERNEL_VIDEO_MEM_SIZE +
        (KERNEL_NR_PT + KERNEL_START_NR_PAGES) * 0x1000 + 0x1000)))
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
  if (!kernelReserve.init((void *) PHYS2VIRT(KERNEL_VIDEO_MEM +
          KERNEL_VIDEO_MEM_SIZE + KERNEL_NR_PT * 0x1000 + 0x1000),
      MINRESERVED))
    return false;


  /* STEP 6: Setting kernel allocator on normal mode */
  u32 nrPageUsed = kAllocator.pagingOK();


  /* STEP 7: Set additional Kernel reserve */
  if (!kernelReserve.init((void *) (PHYS2VIRT(KERNEL_VIDEO_MEM +
          KERNEL_VIDEO_MEM_SIZE + (KERNEL_NR_PT + KERNEL_START_NR_PAGES) *
          0x1000 + 0x1000) + nrPageUsed * 0x1000),
        KERNEL_START_NR_PAGES - nrPageUsed))
    return false;

  /* STEP 8: remove low memory mapping */
  /* TODO: add this features when needed
   * pdt_delete((Pde *) (KERNEL_VIDEO_MEM + KERNEL_VIDEO_MEM_SIZE +
   *     KERNEL_NR_PT * 0x1000));
   * reloadCR3();
   */

  // PAGING IS INITIATED ENJOY :)
  log::info("Paging") << "init";
  return true;
}

void PagingInternalI386::pdt_change(Pde *pde, void *paddr_pt, u16 rights)
{
  if (rights & KERNEL)
  {
    if (rights & WRITE)
      pde->rw = 1;
    else
      pde->rw = 0;

    pde->us = 0;
  }
  else
  {
    pde->us = 1;

    if (rights & WRITE)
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

void PagingInternalI386::pt_change(Pte *pte, void *paddr_page, u16 rights)
{
  if (rights & KERNEL)
  {
    if (rights & WRITE)
      pte->rw = 1;
    else
      pte->rw = 0;

    pte->us = 0;
  }
  else
  {
    pte->us = 1;

    if (rights & WRITE)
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

bool PagingInternalI386::pageTables_create(void **paddr, void **vaddr)
{
  if (!kmap(paddr, vaddr))
    return false;

  clearPage(*vaddr);

  return true;
}

void PagingInternalI386::pageTablesKernel_add(void *paddr, void *vaddr,
    size_t nrPages, u16 flags)
{
  Pte *pte;

  Assert::True((u32) vaddr < KERNEL_AS_BEGIN);
  pte = (Pte *) _kernel_pts_vaddr;
  pte += VIRT2PHYS((u32) vaddr) >> 12;

  for (size_t i = 0; i < nrPages; i++)
  {
    pt_change(pte, paddr, flags | KERNEL);

    paddr = (void *) ((u32) paddr + 0x1000);
    pte++;
  }
}

bool PagingInternalI386::pageTables_add(void *pd_vaddr, void *paddr,
    void *vaddr, size_t nrPages, u16 flags)
{
  unsigned int off_tab = pt_offset(vaddr);
  Pte *pte;
  u16 flags_safe = flags & ~KERNEL;

  Pde *pde = (Pde *) pd_vaddr;
  pde += pdt_offset(vaddr);

  u32 bound_pdt = divUp(nrPages, 0x400);
  u32 bound_pt;

  for (size_t i = 0; i < bound_pdt; i++)
  {
    if (nrPages > 0x400 + off_tab)
      bound_pt = 0x400 - off_tab;
    else
      bound_pt = nrPages;

    nrPages -= bound_pt;

    if (pde->p)
    {
      pte = (Pte *) temporaryMap((void *) (pde->addr << 12));
      if (!pte)
        return false;
    }
    else
    {
      void *pt_paddr;

      if (!kmap(&pt_paddr, (void **) &pte, true))
        return false;

      if (bound_pt == 0x400)
        clearPage((void *) pte);

      pdt_change(pde, pt_paddr, READ | WRITE |
          EXEC | KERNEL);
    }

    if (off_tab)
    {
      pte += off_tab;
      off_tab = 0;
    }

    for (u32 j = off_tab; j < bound_pt; j++)
    {
      pt_change(pte, paddr, flags_safe);

      paddr = (void *) ((u32) paddr + 0x100);
      pte++;
    }

    temporaryUnmap((void *) pte);
    pde++;
  }

  return true;
}

void PagingInternalI386::pageTablesKernel_change(void *vaddr, size_t nrPages,
    u16 rights)
{
  Pte *pte;

  Assert::True((u32) vaddr < KERNEL_AS_BEGIN);
  pte = (Pte *) _kernel_pts_vaddr;
  pte += VIRT2PHYS((u32) vaddr) >> 12;

  for (size_t i = 0; i < nrPages; i++)
  {
    pt_change(pte, 0, rights | KERNEL);

    pte++;
  }
}

bool PagingInternalI386::pageTables_change(void *pd_vaddr, void *vaddr,
    size_t nrPages, u16 flags)
{
  unsigned int off_tab = pt_offset(vaddr);
  Pte *pte;
  u16 flags_safe = flags & ~KERNEL;

  Pde *pde = (Pde *) pd_vaddr;
  pde += pdt_offset(vaddr);

  u32 bound_pdt = divUp(nrPages, 0x400);
  u32 bound_pt;

  for (size_t i = 0; i < bound_pdt; i++)
  {
    if (nrPages > 0x400 + off_tab)
      bound_pt = 0x400 - off_tab;
    else
      bound_pt = nrPages;

    nrPages -= bound_pt;

    if (pde->p)
    {
      pte = (Pte *) temporaryMap((void *) (pde->addr << 12));
      if (!pte)
        return false;
    }
    else
      return false;

    if (off_tab)
    {
      pte += off_tab;
      off_tab = 0;
    }

    for (u32 j = off_tab; j < bound_pt; j++)
    {
      pt_change(pte, 0, flags_safe);
      pte++;
    }

    temporaryUnmap((void *) pte);
    pde++;
  }

  return true;
}

void PagingInternalI386::pageTables_attachKernel(void *pd_vaddr)
{
  Pde *pde = (Pde *) pd_vaddr;
  pde += (KERNEL_AS_BEGIN >> 22);

  for (u32 i = 0; i < KERNEL_NR_PT; i++)
  {
    pdt_change(pde, (void *) (_kernel_pts_paddr + (i << 12)),
        READ | WRITE | EXEC | KERNEL);

    pde++;
  }
}

void PagingInternalI386::pageTablesKernel_free(void *vaddr, size_t nrPages)
{
  Pte *pte;

  Assert::True((u32) vaddr < KERNEL_AS_BEGIN);
  pte = (Pte *) _kernel_pts_vaddr;
  pte += VIRT2PHYS((u32) vaddr) >> 12;

  for (size_t i = 0; i < nrPages; i++)
  {
    pt_delete(pte);
    invalidate(vaddr);

    pte++;
    vaddr = (void *) ((u32) vaddr + 0x1000);
  }
}

bool PagingInternalI386::pageTables_free(void *pd_vaddr, void *vaddr,
    size_t nrPages)
{
  unsigned int off_tab = pt_offset(vaddr);
  Pte *pte;

  Pde *pde = (Pde *) pd_vaddr;
  pde += pdt_offset(vaddr);

  u32 bound_pdt = divUp(nrPages, 0x400);
  u32 bound_pt;

  for (size_t i = 0; i < bound_pdt; i++)
  {
    if (nrPages > 0x400 + off_tab)
      bound_pt = 0x400 - off_tab;
    else
      bound_pt = nrPages;

    nrPages -= bound_pt;

    if (pde->p)
    {
      if (bound_pt == 0x400)
      {
        PMemArea pma((void *) pde->addr, 1, 0);

        if (!setFreePMA(&pma))
          return false;

        pdt_delete(pde);
        continue;
      }
      else
      {
        pte = (Pte *) temporaryMap((void *) (pde->addr << 12));
        if (!pte)
          return false;
      }
    }
    else
    {
      if (off_tab)
        off_tab = 0;
      continue;
    }

    if (off_tab)
    {
      pte += off_tab;
      off_tab = 0;
    }

    for (u32 j = off_tab; j < bound_pt; j++)
    {
      pt_delete(pte);
      pte++;
    }

    temporaryUnmap((void *) pte);
    pde++;
  }

  return true;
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
   * PHYSICAL MAPPING (from low to high addresses)
   * > Low memory overlaping:
   *  - SMP Page
   *  - Kernel stack
   *  - Video Memory
   * > Begining at kmap.paddr:
   *  - Section .text
   *  - Section .rodata
   *  - Section .data
   *  - Section .bss
   *  - Kernel page tables
   *  - Kernel (temporary) page directory
   *  - Kernel reserve start pages
   *  - Start allocator pages
   *
   * VIRTUAL MEMORY (from low to high addresses, new lines are holes)
   *  - Low memory
   *
   *  - SMP Page
   *
   *  - Section .text
   *  - Section .rodata
   *  - Section .data
   *  - Section .bss
   *
   *  - Kernel stack dead page
   *  - Kernel stack
   *
   *  - Video memory
   *  - Kernel page tables
   *  - Kernel (temporary) page directory
   *  - Kernel reserve start pages
   *  - Start allocator pages
   *
   */

  /* compute and find where to put kernel in memory */
  u32 textSize = ((unsigned int) &_etext - (unsigned int) &_stext + 1);
  u32 textSizeAligned = textSize + (0x1000 - (textSize & 0xFFF));
  u32 rodataSize = ((unsigned int) &_erodata - (unsigned int) &_srodata + 1);
  u32 rodataSizeAligned = rodataSize + (0x1000 - (rodataSize & 0xFFF));
  u32 dataSize = ((unsigned int) &_ebss - (unsigned int) &_sdata + 1);
  u32 dataSizeAligned = dataSize + (0x1000 - (dataSize & 0xFFF));

  kmap.binSize = textSizeAligned + rodataSizeAligned + dataSizeAligned;

  kmap.dataSize = KERNEL_NR_PT * 0x1000; // Kernel Page Tables
  kmap.dataSize += 0x1000; // Kernel Page Directory
  kmap.dataSize += MINRESERVED * 0x1000; // Minimal reserved pages
  kmap.dataSize += KERNEL_START_NR_PAGES * 0x1000; // Start allocator pages

  u32 totSize = kmap.binSize + kmap.dataSize;

  kmap.paddr = (u32) bestArea(info, KERNEL_ZONE_NORMAL_START, totSize);
  if (!kmap.paddr)
    return false;

  /* add page table to map the final location */
  Pte *pte = (Pte *) VIRT2PHYS((u32) &_extrapt);
  u32 paddr = kmap.paddr;
  for (u32 i = 0; i < 0x400; i++)
  {
    if (i < (totSize >> 12))
    {
      pt_change(pte, (void *) paddr, READ | WRITE |
          KERNEL);

      paddr += 0x1000;
    }
    else
      pt_delete(pte);

    pte++;
  }

  Pde *pde = (Pde *) &_bootpdt;
  pde += pdt_offset((void *) KERNEL_COPY_VADDR);
  pdt_change(pde, (void *) VIRT2PHYS((u32) &_extrapt), READ |
      WRITE | KERNEL);

  /* init pd entries for kernel mapping */
  u32 dest = KERNEL_COPY_VADDR + kmap.binSize;
  u32 pt_paddr = (u32) kmap.paddr + kmap.binSize;
  _kernel_pts_vaddr = KERNEL_AS_BEGIN + KERNEL_VIDEO_MEM +
    KERNEL_VIDEO_MEM_SIZE;
  _kernel_pts_paddr = pt_paddr;

  u32 pdt_paddr = pt_paddr + KERNEL_NR_PT * 0x1000;
  u32 pdt_vaddr = dest + KERNEL_NR_PT * 0x1000;
  // Add low mem start mapping
  pdt_change((Pde *) pdt_vaddr, (void *) VIRT2PHYS((u32) &_bootpt),
      READ | WRITE | KERNEL);

  u32 *nullPde = (u32 *) pdt_vaddr;
  nullPde++;
  for (u32 i = 1; i < (KERNEL_AS_BEGIN >> 22); i++, nullPde++)
    *nullPde = 0;

  pde = (Pde *) nullPde;
  for (u32 i = 0; i < KERNEL_NR_PT; i++)
  {
    clearPage((void *) dest);

    pdt_change(pde, (void *) pt_paddr, READ | WRITE |
        EXEC | KERNEL);

    pde++;
    pt_paddr += 0x1000;
    dest += 0x1000;
  }

  /* add kernel binary mapping */
  pte = (Pte *) (KERNEL_COPY_VADDR + kmap.binSize);
  pte += VIRT2PHYS((u32) &_stext) >> 12;
  u32 page_paddr = (u32) kmap.paddr;
  for (u32 i = 0; i < (textSizeAligned >> 12); i++)
  {
    pt_change(pte, (void *) page_paddr, READ |
        EXEC | KERNEL);

    page_paddr += 0x1000;
    pte++;
  }

  pte = (Pte *) (KERNEL_COPY_VADDR + kmap.binSize);
  pte += VIRT2PHYS((u32) &_srodata) >> 12;
  for (u32 i = 0; i < (rodataSizeAligned >> 12); i++)
  {
    pt_change(pte, (void *) page_paddr, READ |
        KERNEL);

    page_paddr += 0x1000;
    pte++;
  }

  pte = (Pte *) (KERNEL_COPY_VADDR + kmap.binSize);
  pte += VIRT2PHYS((u32) &_sdata) >> 12;
  for (u32 i = 0; i < (dataSizeAligned >> 12); i++)
  {
    pt_change(pte, (void *) page_paddr, READ |
        WRITE | KERNEL);

    page_paddr += 0x1000;
    pte++;
  }

  /* add needed page for kernel start mapping */
  pte = (Pte *) (KERNEL_COPY_VADDR + kmap.binSize);
  pte += VIRT2PHYS(_kernel_pts_vaddr) >> 12;
  page_paddr = (u32) kmap.paddr + kmap.binSize;
  for (u32 i = 0; i < (kmap.dataSize >> 12); i++)
  {
    pt_change(pte, (void *) page_paddr, READ |
        WRITE | KERNEL);

    page_paddr += 0x1000;
    pte++;
  }

  /* add stack mapping */
  pte = (Pte *) (KERNEL_COPY_VADDR + kmap.binSize);
  pte += VIRT2PHYS((u32) &_bootstack - 0x1000) >> 12;
  pt_change(pte, (void *) (VIRT2PHYS((u32) &_bootstack) - 0x1000),
      READ | WRITE | KERNEL);

  /* add SMP page mapping */
  pte = (Pte *) (KERNEL_COPY_VADDR + kmap.binSize);
  pte += KERNEL_SMP_PAGE >> 12;
  pt_change(pte, (void *) KERNEL_SMP_PAGE, READ |
      WRITE | EXEC | KERNEL);

  /* add video memory mapping */
  pte = (Pte *) (KERNEL_COPY_VADDR + kmap.binSize);
  pte += KERNEL_VIDEO_MEM >> 12;
  page_paddr = KERNEL_VIDEO_MEM;
  for (u32 i = 0; i < (KERNEL_VIDEO_MEM_SIZE >> 12); i++)
  {
    pt_change(pte, (void *) page_paddr, READ | WRITE |
        KERNEL);

    pte++;
    page_paddr += 0x1000;
  }

  /* copy kernel sections */
  dest = KERNEL_COPY_VADDR;

  memcpy((void *) dest, &_stext, textSize);
  dest += textSizeAligned;

  memcpy((void *) dest, &_srodata, rodataSize);
  dest += rodataSizeAligned;

  memcpy((void *) dest, &_sdata, dataSize);
  dest += dataSizeAligned;

  /* load new page directory */
  __asm__ __volatile__ (
    "mov %%eax, %%cr3 \n"
  :
  : "a" (pdt_paddr)
  :
  );

  return true;
}

#endif /* !MIKRO64 */

}
