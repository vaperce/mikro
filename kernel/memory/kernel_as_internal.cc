/**
 * \file kernel_as_internal.cc
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief Kernel address space internal
 */

#include "allocator.hh"
#include "memory/kernel_as_internal.hh"
#include "paging.hh"

namespace mem
{

bool KernelASInternal::kmap(void **paddr, void **vaddr, int flags)
{
  PMemArea *pma = pi.physAllocator.getFreePMA(0, ZONE_NORMAL);

  if (!pma)
    return false;

  *paddr = pma->begin();

  if (!(flags & KMAP_NOLOCK))
    lock.lock();

  *vaddr = kernelVMAS.findRoom(1, true);
  if (!*vaddr)
  {
    if (!(flags & KMAP_NOLOCK))
      lock.unlock();
    return false;
  }

  pi.impl.pageTableKernel.add(*paddr, *vaddr, 1, READ | WRITE);

  if (!(flags & KMAP_TEMPORARY))
  {
    List<PMemArea*> *pmas = new(CRITICAL) List<PMemArea*>(CRITICAL);
    assert(!pmas);
    assert(!pmas->push_front(pma));
    pma->up();

    Pair<Set<VMemArea>::Iterator, bool> ins_res =
      kernelVMAS.insert(VMemArea(pmas, *vaddr, 1));

    assert(ins_res.first == kernelVMAS.end());
  }

  if (!(flags & KMAP_NOLOCK))
    lock.unlock();

  return true;
}

bool KernelASInternal::kunmap(void *vaddr)
{
  if (!vaddr)
    return true;

  lock.lock();
  Set<VMemArea>::Iterator it = kernelVMAS.find(VMemArea(0, vaddr, 0x1000));

  if (it == kernelVMAS.end() || !(*it).getPMAS() ||
      (*it).getFlag(VMemArea::ZONE_RESERVED))
  {
    lock.unlock();
    return false;
  }

  PMemArea *pma = *(*it).getPMAS()->begin();
  pi.impl.pageTableKernel.free(pma->begin(), pma->nrPages());

  kernelVMAS.erase(it);
  lock.unlock();

  if (!pi.physAllocator.setFreePMA(pma))
    return false;

  return true;
}

void *KernelASInternal::temporaryMap(void *paddr)
{
  void *vaddr = kernelVMAS.findRoom(1, true);
  if (!vaddr)
    return 0;

  pi.impl.pageTableKernel.add(paddr, vaddr, 1, READ | WRITE);
  return vaddr;
}

void KernelASInternal::temporaryUnmap(void *vaddr)
{
  pi.impl.pageTableKernel.free(vaddr, 1);
}

}
