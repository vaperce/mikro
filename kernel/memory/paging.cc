/**
 * \file paging.cc
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief Generic Paging utilities
 */

#include <paging.hh>

namespace mem
{

AddressSpace::~AddressSpace()
{

}

void *AddressSpace::mmap(const size_t nr_pages, char flags)
{
  (void)nr_pages;
  (void)flags;
  return 0;
}

void *AddressSpace::mmap(const void *paddr, const size_t nr_pages, u16 flags)
{
  (void)paddr;
  (void)nr_pages;
  (void)flags;
  return 0;
}

void *AddressSpace::mmap(const AddressSpace &ad, const void *vaddr)
{
  (void)vaddr;
  (void)ad;
  return 0;
}

bool AddressSpace::changeRights(void *vaddr, char rights)
{
  (void)rights;
  (void)vaddr;
  return true;
}

bool AddressSpace::munmap(void *vaddr)
{
  (void)vaddr;
  _pi = 0;
  _vaddr_pdt = 0;
  _paddr_pdt = 0;

  return true;
}

AddressSpace::AddressSpace(PagingInternal *pi)
  : _pi(pi)
{

}

KernelAddressSpace::KernelAddressSpace(PagingInternal *pi)
  : _pi(pi)
{

}

KernelAddressSpace::~KernelAddressSpace()
{

}

void *KernelAddressSpace::mmap(const size_t nr_pages, u16 rights)
{
  (void)nr_pages;
  (void)rights;
  _pi = 0;
  return 0;
}

void *KernelAddressSpace::mmap(const void *paddr, const size_t nr_pages,
    u16 rights)
{
  (void)nr_pages;
  (void)rights;
  (void)paddr;
  return 0;
}

void *KernelAddressSpace::mmap(const AddressSpace &ad, const void *vaddr)
{
  (void)ad;
  (void)vaddr;
  return 0;
}

bool KernelAddressSpace::changeRights(void *vaddr, char rights)
{
  (void)rights;
  (void)vaddr;
  return true;
}

bool KernelAddressSpace::munmap(void *vaddr)
{
  (void)vaddr;
  return true;
}

}
