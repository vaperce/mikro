/**
 * \file paging_i.cc
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief Paging entry point for x86
 */

#include <display_manager.hh>
#include <x86/paging_i.hh>

namespace mem
{

#ifndef MIKRO64
/* i386 case */

// Maybe it's a good idea, maybe not
bool PagingI386::init(multiboot_info_t *info)
{
  /* STEP 1: init kernel address space structures */

  // Try to allocate after kernel binary kernel size must be < 0x10000
  // ie 10 pages
  // Maybe something more clever should be done, like parsing elf
  const unsigned int after_kernel = 0x110000;

  // Check memory upper bound
  unsigned int mem_upper = 0;
  multiboot_mmap_entry *mmap_entry = (multiboot_mmap_entry *) info->mmap_addr;
  for (unsigned int i = 0; i < info->mmap_length; i++)
  {
    u32 mem_start = mmap_entry->addr;
    u32 mem_end = mmap_entry->addr + mmap_entry->len;

    if (mmap_entry->type == MULTIBOOT_MEMORY_AVAILABLE &&
        after_kernel < mem_end && mem_start <= after_kernel)
    {
      mem_upper = mem_end;
      break;
    }

    mmap_entry++;
  }

  if (!mem_upper)
  {
    dsp::kout << "OOPS! CANNOT ALLOCATE MEMORY FOR PAGING.\n" <<
      "Your system is either weird or running on to few memory for Mikro!\n";
    return false;
  }
  else if (mem_upper > (unsigned int) kernelLimit())
    mem_upper = (unsigned int)kernelLimit();

  Pde *cur_pde = (Pde *) after_kernel;
  Pte *cur_pte = (Pte*) (after_kernel + 0x1000);
  unsigned int *cur_page = (unsigned int *) ((char *) cur_pte +
      (0x1000 * ((mem_upper / 0x400000) + ((mem_upper % 0x400000) % 1))));
  pdt_init((void *) after_kernel);

  unsigned int counter_pages = 0;
  unsigned int counter_pte = 0;

  for (unsigned int paddr = 0; paddr < mem_upper; paddr += 0x1000)
  {
    *cur_page = paddr;

    if (++counter_pages == 0x400)
    {
      pt_change(cur_pte, (void *) ((unsigned int) cur_page & (~0x1000)),
        Paging::READ & Paging::WRITE & Paging::EXEC);
      counter_pages = 0;

      if (++counter_pte == 0x400)
      {
        pdt_change(cur_pde, (void *) ((unsigned int) cur_pte & (~0x1000)),
          Paging::READ & Paging::WRITE & Paging::EXEC);
        counter_pte = 0;
      }

      cur_pte++;
    }

    cur_page++;

    if ((unsigned int) cur_page >= mem_upper)
    {
      dsp::kout << "OOPS! CANNOT CONTINUE ALLOCATING MEMORY FOR PAGING.\n" <<
        "Your system is certainly running on to few memory for Mikro!\n";
      return false;
    }
  }

  return true;
}

void PagingI386::pdt_init(void *pdt_addr)
{
  Pde *pde = (Pde *) pdt_addr;

  for (unsigned int i = 0; i < 1024; i++)
  {
    pde->p = 0;
    pde++;
  }
}

void PagingI386::pdt_change(void *pde_addr, void *paddr_pt, char rights)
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
  pde->addr = ((unsigned int) paddr_pt) >> 12;
}

void PagingI386::pt_init(void *pte_addr)
{
  Pte *pte = (Pte *) pte_addr;

  for (unsigned int i = 0; i < 1024; i++)
  {
    pte->p = 0;
    pte++;
  }
}

void PagingI386::pt_change(void *pte_addr, void *paddr_page, char rights)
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

  pte->addr = ((unsigned int) paddr_page) >> 12;
}

void PagingI386::pageTables_create()
{

}

void PagingI386::pageTables_add(void *pd_addr, void *paddr, void *vaddr,
    char rights)
{
  unsigned int off_dir = pdt_offset(vaddr);
  unsigned int off_tab = pte_offset(vaddr);
  unsigned int off_page = page_offset(vaddr);

  pdt_change((void *) ((char *) pd_addr + off_dir), rights);
}

void PagingI386::pageTables_change(void *pd_addr, char rights)
{
}

void PagingI386::pageTables_attachKernel(void *pd_addr, char rights)
{
}

void PagingI386::pageTables_free(void *pd_addr, void *vaddr)
{
}

#endif /* !MIKRO64 */

}
