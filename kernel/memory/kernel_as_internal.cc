/**
 * \file kernel_as_internal.cc
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief Kernel address space internal
 */

#include "allocator.hh"
#include "cpu.hh"
#include "memory/kernel_as_internal.hh"
#include "memory/paging_internal.hh"
#include "paging.hh"

namespace mem
{

void IPCPageManager::init()
{
  _ipcVaddr = pi.kASInternal.kernelVMAS.findRoom(cpu::number, true);
  assert(_ipcVaddr);

  VMemArea *vma = new(CRITICAL) VMemArea(_ipcVaddr, cpu::number);
  Pair<Set<VMemArea *>::Iterator, bool> ins_res =
    pi.kASInternal.kernelVMAS.insert(vma);
  assert(ins_res.first != pi.kASInternal.kernelVMAS.end());

  _ipcPMAs = new(CRITICAL) PMemArea*[cpu::number];
  assert(_ipcPMAs);
}

void *IPCPageManager::mapIPC(PMemArea *pma, size_t page_offset)
{
  void *vaddr = (void *) ((size_t) _ipcVaddr + (cpu::myself->id << 12));
  void *paddr = (void *) ((size_t) pma->begin() + (page_offset << 12));

  _ipcPMAs[cpu::myself->id] = pma;

  pi.impl.pageTableKernel.add(paddr, vaddr, 1, READ);

  return vaddr;
}

void IPCPageManager::unmapIPC()
{
  void *vaddr = (void *) ((size_t) _ipcVaddr + (cpu::myself->id << 12));
  PMemArea *pma = _ipcPMAs[cpu::myself->id];
  _ipcPMAs[cpu::myself->id] = 0;

  pi.impl.pageTableKernel.free(vaddr, 1);
  pi.physAllocator.deallocateOrder(pma);
}

bool KernelASInternal::kmap(void **paddr, void **vaddr, int flags)
{
  PMemArea *pma;

  if (!(flags & KMAP_NOLOCK))
    lock.lock();

  *vaddr = kernelVMAS.findRoom(1, true);
  if (!*vaddr)
    goto error;

  pma = pi.physAllocator.allocateOrder(0, STANDARD);
  if (!pma)
    goto error;
  *paddr = pma->begin();

  if (!(flags & KMAP_TEMPORARY))
  {
    VMemArea *vma = new(CRITICAL) VMemArea(*vaddr, 1);
    if (!vma)
    {
      pi.physAllocator.deallocateOrder(pma);
      goto error;
    }

    assert(vma->pmas.push_front(pma));

    Pair<Set<VMemArea *>::Iterator, bool> ins_res = kernelVMAS.insert(vma);

    assert(ins_res.first != kernelVMAS.end());
  }

  pi.impl.pageTableKernel.add(*paddr, *vaddr, 1, READ | WRITE);

  if (!(flags & KMAP_NOLOCK))
    lock.unlock();

  return true;

error:
  if (!(flags & KMAP_NOLOCK))
    lock.unlock();
  return false;
}

void KernelASInternal::kunmap(void *vaddr)
{
  if (!vaddr)
    return;

  VMemArea findVMA(vaddr, 0x1000);

  lock.lock();
  Set<VMemArea *>::Iterator it = kernelVMAS.find(&findVMA);

  assert(it != kernelVMAS.end());
  assert(!(*it)->getFlag(VMemArea::ZONE_RESERVED));
  assert(!(*it)->pmas.empty());
  assert((*(*it)->pmas.begin())->nrPages() == 1);

  pi.impl.pageTableKernel.free(vaddr, 1);

  PMemArea *pma = *(*it)->pmas.begin();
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
