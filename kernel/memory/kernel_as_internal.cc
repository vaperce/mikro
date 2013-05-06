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
  PMemArea *pma = pi.physAllocator.allocateOrder(0, ZONE_NORMAL);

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

void KernelASInternal::kunmap(void *vaddr)
{
  if (!vaddr)
    return;

  lock.lock();
  Set<VMemArea>::Iterator it = kernelVMAS.find(VMemArea(0, vaddr, 0x1000));

  assert(it == kernelVMAS.end());
  assert(!(*it).getPMAS());
  assert((*it).getFlag(VMemArea::ZONE_RESERVED));
  assert((*it).getPMAS()->size() != 1);
  assert((*(*it).getPMAS()->begin())->nrPages() != 1);

  pi.impl.pageTableKernel.free(vaddr, 1);

  PMemArea *pma = *(*it).getPMAS()->begin();
  kernelVMAS.erase(it);

  pi.physAllocator.deallocateOrder(pma);
  lock.unlock();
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
