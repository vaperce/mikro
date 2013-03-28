/**
 * \file kernel_reserve.cc
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief Kernel reserve
 */

#include "allocator.hh"
#include "memory/kernel_reserve.hh"
#include "paging.hh"

namespace mem
{

bool KernelReserve::init(void *begin_vaddr, size_t nrPages)
{
  void *vaddr = begin_vaddr;
  for (u32 i = 0; i < nrPages; i++)
  {
    ReservedPage *reserved = new(CRITICAL) ReservedPage(vaddr);

    if (!reserved)
      return false;

    // TODO: use lock free list
    // Well, as it is init, in this case we don't really care here
    reserved->next = _reserve;
    _reserve = reserved;

    _nrReserved++; // Must be atomic or in spin lock

    vaddr = (void *) ((size_t) vaddr + 0x1000);
  }

  return true;
}

bool KernelReserve::check()
{
  // TODO: handle low mem issue
  long reserveStatus = status();
  void *vaddr;
  void *paddr;
  ReservedPage *reserved;

  if (reserveStatus > 0)
  {
    for (long i = 0; i < reserveStatus; i++)
    {
      if (!pi.kASInternal.kmap(&paddr, &vaddr))
        return false; // Low Mem issue

      reserved = new(CRITICAL) ReservedPage(vaddr);

      if (!reserved)
        return false; // Low Mem issue

      // TODO: use lock free list
      reserved->next = _reserve;
      _reserve = reserved;

      _nrReserved++; // Must be atomic or in spin lock
    }
  }

  return true;
}

bool KernelReserve::onUnmapKernel(VMemArea &vma)
{
  // TODO
  (void) vma;

  return true;
}

bool KernelReserve::onUnmapUser(VMemArea &vma)
{
  // TODO
  (void)vma;

  return true;
}

void *KernelReserve::get()
{
  // TODO: trigger low mem case
  if (!_nrReserved)
    return 0;

  ReservedPage *reserved;
  void *res;

  // TODO: use lock free list
  reserved = _reserve;
  _reserve = reserved->next;
  _nrReserved--; // Must be atomic or in spin lock

  res = reserved->vaddr;
  delete reserved;

  return res;
}

}
