/**
 * \file paging.cc
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief Generic Paging utilities
 */

#include "memory/paging_tools.hh"
#include "paging.hh"

namespace mem
{

KernelAddressSpace kernelAD;

/*
 * USER ADDRESS SPACE
 * ==================
 */

AddressSpace::~AddressSpace()
{
  pi.impl.pageTableUser.clear(_vaddr_pdt);
}

bool AddressSpace::init()
{
  if (!pi.impl.pageTableUser.create(&_paddr_pdt, &_vaddr_pdt))
    return false;

  pi.impl.pageTableUser.attachKernel(_vaddr_pdt);
  return true;
}

void *AddressSpace::mmap(void *vaddr, const size_t nrPages, u16 flags)
{
  void *realVaddr = 0;

  if (!nrPages)
    return 0;

  pi.kReserve.check();

  _lock.lock();
  List<PMemArea *> *pmas = pi.physAllocator.allocate(nrPages, flags);

  if (!pmas)
    return 0;

  realVaddr = mmapHandleVirtual(vaddr, nrPages, pmas, 0);
  if (!realVaddr)
  {
    pi.physAllocator.deallocate(pmas);
    _lock.unlock();
    return 0;
  }

  assert(mmapHandlePhysical(realVaddr, nrPages, pmas, flags));

  _lock.unlock();

  return realVaddr;
}

void *AddressSpace::mmap(void *vaddr, void *paddr, const size_t nrPages,
    u16 flags)
{
  void *realVaddr = 0;

  if (!nrPages)
    return 0;

  pi.kReserve.check();
  paddr = tools::alignOnPage(paddr);

  _lock.lock();
  // TODO: add kernel physical allocator mechanism

  realVaddr = mmapHandleVirtual(vaddr, nrPages, 0, VMemArea::ZONE_RESERVED);
  if (!realVaddr)
  {
    _lock.unlock();
    return 0;
  }

  assert(pi.impl.pageTableUser.add(_vaddr_pdt, paddr, realVaddr, nrPages,
        flags));

  _lock.unlock();

  return realVaddr;
}

void *AddressSpace::mmap(void *vaddr, AddressSpace &ad, void *vaddrInAD,
          const size_t nrPages, u16 flags)
{
  void *realVaddr = 0;

  if (!nrPages)
    return 0;

  vaddrInAD = tools::alignOnPage(vaddrInAD);
  pi.kReserve.check();

  pi.shareLock.lock();
  _lock.lock();
  ad._lock.lock();

  Set<VMemArea>::Iterator it = ad._vmas.find(VMemArea(0, vaddrInAD, 1));

  if (it == ad._vmas.end() || !(*it).getPMAS() || (*it).nrPages() != nrPages)
  {
    ad._lock.unlock();
    _lock.unlock();
    pi.shareLock.unlock();

    return 0;
  }
  List<PMemArea *> *pmas = (*it).getPMAS();

  realVaddr = mmapHandleVirtual(vaddr, nrPages, pmas, 0);
  if (!realVaddr)
  {
    ad._lock.unlock();
    _lock.unlock();
    pi.shareLock.unlock();

    return 0;
  }

  assert(mmapHandlePhysical(realVaddr, nrPages, pmas, flags));

  ad._lock.unlock();
  _lock.unlock();
  pi.shareLock.unlock();

  return realVaddr;
}

bool AddressSpace::changeRights(void *vaddr, u16 flags)
{
  if (!vaddr)
    return false;

  vaddr = tools::alignOnPage(vaddr);

  _lock.lock();
  Set<VMemArea>::Iterator it = _vmas.find(VMemArea(0, vaddr, 1));

  if (it == _vmas.end() || !(*it).getPMAS())
    return false;

  List<PMemArea *> *pmas = (*it).getPMAS();
  size_t curVaddr = (size_t) vaddr;
  size_t pmaNrPages;
  size_t curNrPages = (*it).nrPages();

  for (List<PMemArea *>::Iterator it = pmas->begin(); it != pmas->end(); ++it)
  {
    pmaNrPages = (*it)->nrPages();
    if (pmaNrPages > curNrPages)
      pmaNrPages = curNrPages;

    if (!pi.impl.pageTableUser.change(_vaddr_pdt, (void *) curVaddr,
          pmaNrPages, flags))
      return false;

    curVaddr += pmaNrPages << 12;
    curNrPages -= pmaNrPages;
  }

  _lock.unlock();

  return true;
}

bool AddressSpace::munmap(void *vaddr)
{
  if (!vaddr)
    return true;

  vaddr = tools::alignOnPage(vaddr);

  _lock.lock();
  Set<VMemArea>::Iterator it = _vmas.find(VMemArea(0, vaddr, 1));

  if (it == _vmas.end())
  {
    _lock.unlock();
    return false;
  }

  if ((*it).getFlag(VMemArea::ZONE_RESERVED))
  {
    // TODO
  }
  else
  {
    List<PMemArea *> *pmas = (*it).getPMAS();
    if (!pmas)
    {
      _lock.unlock();
      return false;
    }

    pi.physAllocator.deallocate(pmas);
    // TODO: fix this issue
    //delete pmas;
  }

  pi.impl.pageTableUser.free(_vaddr_pdt, vaddr, (*it).nrPages());
  _vmas.erase(it);
  _lock.unlock();

  return true;
}

void AddressSpace::mmapVM86()
{
  _lock.lock();

  assert(pi.impl.pageTableUser.add(_vaddr_pdt, (void *) 0x0, (void *) 0x0, 1,
        READ | WRITE | EXEC));

  _lock.unlock();
}

void AddressSpace::munmapVM86()
{
  _lock.lock();
  assert(pi.impl.pageTableUser.free(_vaddr_pdt, (void *) 0x0, 1));
  _lock.unlock();
}

void *AddressSpace::mmapHandleVirtual(void *vaddr, const size_t nrPages,
    List<PMemArea *> *pmas, u16 flags)
{
  void *res = 0;

  vaddr = tools::alignOnPage(vaddr);

  if (vaddr && _vmas.fitIn((unsigned long) vaddr, nrPages, false))
      res = vaddr;

  if (!res)
    res = _vmas.findRoom(nrPages, false);

  if (!res)
    return 0;

  Pair<Set<VMemArea>::Iterator, bool> ins_res =
    _vmas.insert(VMemArea(pmas, res, nrPages));

  if (ins_res.first == _vmas.end())
    return 0;

  (*ins_res.first).setFlags(flags);

  if (pmas)
    PagingTools::setUp(pmas);

  return res;
}

bool AddressSpace::mmapHandlePhysical(void *vaddr, const size_t nrPages,
    List<PMemArea *> *pmas, u16 flags)
{
  size_t curVaddr = (size_t) vaddr;
  size_t pmaNrPages;
  size_t curNrPages = nrPages;

  for (List<PMemArea *>::Iterator it = pmas->begin(); it != pmas->end(); ++it)
  {
    pmaNrPages = (*it)->nrPages();
    if (pmaNrPages > curNrPages)
      pmaNrPages = curNrPages;

    if (!pi.impl.pageTableUser.add(_vaddr_pdt, (*it)->begin(),
          (void *) curVaddr, pmaNrPages, flags))
      return false;

    curVaddr += pmaNrPages << 12;
    curNrPages -= pmaNrPages;
  }

  return true;
}

/*
 * KERNEL ADDRESS SPACE
 * ====================
 */

void *KernelAddressSpace::mmap(void *vaddr, const size_t nrPages, u16 flags)
{
  void *realVaddr = 0;

  if (!nrPages)
    return 0;

  pi.kReserve.check();

  pi.kASInternal.lock.lock();

  List<PMemArea *> *pmas = pi.physAllocator.allocate(nrPages, flags);
  if (!pmas)
  {
    pi.kASInternal.lock.unlock();
    return 0;
  }

  realVaddr = mmapHandleVirtual(vaddr, nrPages, pmas, 0);
  if (!realVaddr)
  {
    pi.physAllocator.deallocate(pmas);
    pi.kASInternal.lock.unlock();
    return 0;
  }

  mmapHandlePhysical(realVaddr, nrPages, pmas, flags);

  pi.kASInternal.lock.unlock();

  return realVaddr;
}

void *KernelAddressSpace::mmap(void *vaddr, void *paddr,
    const size_t nrPages, u16 flags)
{
  void *realVaddr = 0;

  if (!nrPages)
    return 0;

  pi.kReserve.check();
  paddr = tools::alignOnPage(paddr);

  // TODO: add kernel physical allocator mechanism

  pi.kASInternal.lock.lock();

  realVaddr = mmapHandleVirtual(vaddr, nrPages, 0, VMemArea::ZONE_RESERVED);
  if (!realVaddr)
    return 0;

  pi.impl.pageTableKernel.add(paddr, (void *) realVaddr, nrPages, flags);

  pi.kASInternal.lock.unlock();

  return realVaddr;
}

void *KernelAddressSpace::mmap(void *vaddr, AddressSpace &ad,
    void *vaddrInAD, const size_t nrPages, u16 flags)
{
  void *realVaddr = 0;

  if (!nrPages)
    return 0;

  vaddrInAD = tools::alignOnPage(vaddrInAD);
  pi.kReserve.check();

  ad._lock.lock();
  pi.kASInternal.lock.lock();
  Set<VMemArea>::Iterator it = ad._vmas.find(VMemArea(0, vaddrInAD, 1));

  if (it == ad._vmas.end() || !(*it).getPMAS() || (*it).nrPages() != nrPages)
  {
    pi.kASInternal.lock.unlock();
    ad._lock.unlock();

    return 0;
  }
  List<PMemArea *> *pmas = (*it).getPMAS();

  realVaddr = mmapHandleVirtual(vaddr, nrPages, pmas, 0);
  if (!realVaddr)
  {
    pi.kASInternal.lock.unlock();
    ad._lock.unlock();

    return 0;
  }

  mmapHandlePhysical(realVaddr, nrPages, pmas, flags);
  pi.kASInternal.lock.unlock();
  ad._lock.unlock();

  return realVaddr;
}

void *KernelAddressSpace::mmap(AddressSpace &ad, void *vaddr,
    const size_t size, u16 flags, void **munmapVaddr)
{
  void *munmapRealVaddr = 0;
  void *realVaddr = 0;

  if (!size)
    return 0;

  pi.kReserve.check();

  ad._lock.lock();
  pi.kASInternal.lock.lock();
  Set<VMemArea>::Iterator it = ad._vmas.insideVMA((size_t) vaddr, size);

  if (it == ad._vmas.end() || !(*it).getPMAS())
  {
    pi.kASInternal.lock.unlock();
    ad._lock.unlock();

    return 0;
  }
  List<PMemArea *> *pmas = (*it).getPMAS();

  munmapRealVaddr = mmapHandleVirtual(0, (*it).nrPages(), pmas, 0);
  if (!munmapRealVaddr)
  {
    pi.kASInternal.lock.unlock();
    ad._lock.unlock();

    return 0;
  }

  mmapHandlePhysical(munmapRealVaddr, (*it).nrPages(), pmas, flags);
  *munmapVaddr = munmapRealVaddr;
  realVaddr = (void *) ((size_t) vaddr - (size_t) (*it).begin() +
      (size_t) munmapRealVaddr);

  pi.kASInternal.lock.unlock();
  ad._lock.unlock();

  return realVaddr;
}

bool KernelAddressSpace::changeRights(void *vaddr, u16 flags)
{
  if (!vaddr)
    return false;

  vaddr = tools::alignOnPage(vaddr);

  pi.kASInternal.lock.lock();
  Set<VMemArea>::Iterator it = pi.kASInternal.kernelVMAS.find(
      VMemArea(0, vaddr, 1));

  if (it == pi.kASInternal.kernelVMAS.end() || !(*it).getPMAS())
    return false;

  List<PMemArea *> *pmas = (*it).getPMAS();
  size_t curVaddr = (size_t) vaddr;
  size_t pmaNrPages;
  size_t curNrPages = (*it).nrPages();

  for (List<PMemArea *>::Iterator it = pmas->begin(); it != pmas->end(); ++it)
  {
    pmaNrPages = (*it)->nrPages();
    if (pmaNrPages > curNrPages)
      pmaNrPages = curNrPages;

    pi.impl.pageTableKernel.change((void *) curVaddr, pmaNrPages, flags);

    curVaddr += pmaNrPages << 12;
    curNrPages -= pmaNrPages;
  }

  pi.kASInternal.lock.unlock();

  return true;
}

bool KernelAddressSpace::munmap(void *vaddr)
{
  if (!vaddr)
    return true;

  vaddr = tools::alignOnPage(vaddr);

  pi.kASInternal.lock.lock();
  Set<VMemArea>::Iterator it = pi.kASInternal.kernelVMAS.find(
      VMemArea(0, vaddr, 1));

  if (it == pi.kASInternal.kernelVMAS.end())
  {
    pi.kASInternal.lock.unlock();
    return false;
  }

  if ((*it).getFlag(VMemArea::ZONE_RESERVED))
  {
    // TODO
  }
  else
  {
    List<PMemArea *> *pmas = (*it).getPMAS();
    if (!pmas)
    {
      pi.kASInternal.lock.unlock();
      return false;
    }

    pi.physAllocator.deallocate(pmas);
    // TODO: fix this issue
    //delete pmas;
  }

  pi.impl.pageTableKernel.free(vaddr, (*it).nrPages());
  pi.kASInternal.kernelVMAS.erase(it);
  pi.kASInternal.lock.unlock();

  return true;
}

void *KernelAddressSpace::mmapHandleVirtual(void *vaddr, const size_t nrPages,
    List<PMemArea *> *pmas, u16 flags)
{
  void *res = 0;

  vaddr = tools::alignOnPage(vaddr);

  if (vaddr &&
      pi.kASInternal.kernelVMAS.fitIn((unsigned long) vaddr, nrPages, true))
    res = vaddr;

  if (!res)
    res = pi.kASInternal.kernelVMAS.findRoom(nrPages, true);

  if (!res)
    return 0;

  Pair<Set<VMemArea>::Iterator, bool> ins_res =
    pi.kASInternal.kernelVMAS.insert(VMemArea(pmas, res, nrPages));

  if (ins_res.first == pi.kASInternal.kernelVMAS.end())
    return 0;

  (*ins_res.first).setFlags(flags);

  if (pmas)
    PagingTools::setUp(pmas);

  return res;
}

void KernelAddressSpace::mmapHandlePhysical(void *vaddr, const size_t nrPages,
    List<PMemArea *> *pmas, u16 flags)
{
  unsigned long curVaddr = (unsigned long) vaddr;
  size_t pmaNrPages;
  size_t curNrPages = nrPages;

  for (List<PMemArea *>::Iterator it = pmas->begin(); it != pmas->end();
      ++it)
  {
    pmaNrPages = (*it)->nrPages();
    if (pmaNrPages > curNrPages)
      pmaNrPages = curNrPages;

    pi.impl.pageTableKernel.add((*it)->begin(), (void *) curVaddr,
        pmaNrPages, flags);

    curVaddr += pmaNrPages << 12;
    curNrPages -= pmaNrPages;
  }
}

void tools::clearPage(void *page)
{
#ifdef MIKRO64
  u64 *data = (u64 *) page;

  // In compiler, we trust
  for (u32 i = 0; i < 0x200; i++, data++)
    *data = 0;
#else /* MIKRO64 */
  u32 *data = (u32 *) page;

  // In compiler, we trust
  for (u32 i = 0; i < 0x400; i++, data++)
    *data = 0;
#endif /* MIKRO64 */
}

}
