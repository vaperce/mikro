/**
 * \file paging.cc
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief Paging entry point for x86
 */

#include <paging.hh>
#include <paging_handler.hh>

#ifndef MIKRO64
/* i386 case */

bool Paging::init(multiboot_info_t *info)
{
  PageTableOperationI386 ops;

  multiboot_mmap_entry *mmap_entry = (void *) info->mmap_addr;
  
}

void PageTableOperationI386::pdt_init(void *pdt_addr)
{
  Pde *pde = pdt_addr;

  for (unsigned int i = 0; i < 1024; i++)
  {
    pde->p = 0;
    pde++;
  }
}

void PageTableOperationI386::pdt_change(void *pde_addr, void *paddr_pt,
    u16 rights)
{
  Pde *pde = pde_addr;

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

void PageTableOperationI386::pt_init(void *pte_addr)
{
  Pte *pte = pte_addr;

  for (unsigned int i = 0; i < 1024; i++)
  {
    pte->p = 0;
    pte++;
  }
}

void PageTableOperationI386::pt_change(void *pte_addr, void *paddr_page,
    u16 rights)
{
  Pte *pte = pte_addr;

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

void Paging::pageTables_create(void *pd_addr, void *paddr, void *vaddr,
    char flags)
{
  Pde *pde = pd_addr;

  unsigned int directory = ((unsigned int) vaddr) >> 22;
  unsigned int table = ((unsigned int) vaddr) >> 12;
  unsigned int offset = ((unsigned int) vaddr) & 0xFFF;


  for (unsigned int i = 0; i < 1024; i++)
  {
    if (i == directory)
    {
      pde->p = 1;
      pde->rw = (flags & Page::READ_PROTECTED) &&
        (flags & Page::WRITE_PROTECTED);
      pde->us = flags & Page::READ_PROTECTED;
      pde->pwt = 0; // TODO: check & fix
      pde->pcd = 0; // TODO: check & fix
      pde->a = 0;
      pde->pse = 0;
      if (paging_set)
      {
        PhysicalMemoryArea pma = Paging::getFreePMA(1);
        pde->addr = pma->paddr_begin;
      }
      else
        pde->addr = pd_addr + 0x1000;
    }
    else
      pde->p = 0;
    pde += 4;
  }
}

void Paging::pageTables_add(void *pd_addr, void *paddr, void *vaddr,
    char rights)
{
  unsigned int directory = ((unsigned int) vaddr) >> 22;
  unsigned int table = ((unsigned int) vaddr) >> 12;
  unsigned int offset = ((unsigned int) vaddr) & 0xFFF;

  Pde *pde = pd_addr + directory;
}

void Paging::pageTables_chg(void *pd_addr, char rights)
{

}

void Paging::pageTables_del(void *pd_addr, void *vaddr)
{

}


PhysicalMemoryArea *Paging::getFreePMA(unsigned int nr_page)
{

}

#endif /* !MIKRO64 */
