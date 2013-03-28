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

bool KernelASInternal::kmap(void **paddr, void **vaddr, bool temporary)
{
  PMemArea *pma = pi.physAllocator.getFreePMA(0, ZONE_NORMAL);
  List<PMemArea*> *pmas;

  if (!pma)
    return false;

  *paddr = pma->begin();

  if (!temporary)
  {
    pmas = new(CRITICAL) List<PMemArea*>(CRITICAL);

    if (!pmas)
      return false;

    if (!pmas->push_front(pma))
      return false;

    pma->up();
  }

  // spin kernelVMAS lock
  *vaddr = kernelVMAS.findRoom(1, true);
  if (!*vaddr)
  {
    // TODO: free PMAs
    // spin kernelVMAS lock
    return false;
  }

  pi.impl.pageTableKernel.add(*paddr, *vaddr, 1, READ | WRITE);

  if (!temporary)
  {
    List<PMemArea*> *pmas = new(CRITICAL) List<PMemArea*>(CRITICAL);
    if (!pmas)
      return false;

    if (!pmas->push_front(pma))
      return false;

    pma->up();

    Pair<Set<VMemArea>::Iterator, bool> ins_res =
      kernelVMAS.insert(VMemArea(pmas, *vaddr, 1));

    if (ins_res.first == kernelVMAS.end())
    {
      // TODO: free PMAs
      // spin kernelVMAS unlock
      return false;
    }
    // spin kernelVMAS unlock
  }
  else
    delete pma;

  return true;
}

bool KernelASInternal::kunmap(void *vaddr)
{
  if (!vaddr)
    return true;

  // spin lock
  Set<VMemArea>::Iterator it = kernelVMAS.find(VMemArea(0, vaddr, 0x1000));

  if (it == kernelVMAS.end() || !(*it).getPMAS())
    return false;

  PMemArea *pma = *(*it).getPMAS()->begin();
  pi.impl.pageTableKernel.free(pma->begin(), pma->nrPages());

  if ((*it).getFlag(VMemArea::ZONE_RESERVED)) // FIXME: assert??
    return false;

  if (!pi.physAllocator.setFreePMA(pma))
      return false;

  kernelVMAS.erase(it);
  // spin unlock
  return true;
}

void *KernelASInternal::temporaryMap(void *paddr)
{
  // spin kernelVMAS lock
  void *vaddr = kernelVMAS.findRoom(1, true);
  if (!vaddr)
  {
    // spin kernelVMAS unlock
    return 0;
  }

  pi.impl.pageTableKernel.add(paddr, vaddr, 1, READ | WRITE);
  return vaddr;
}

void KernelASInternal::temporaryUnmap(void *vaddr)
{
  pi.impl.pageTableKernel.free(vaddr, 1);
  // spin kernelVMAS unlock
}

}
