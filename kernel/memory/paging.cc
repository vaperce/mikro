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

AddressSpace::~AddressSpace()
{

}

bool AddressSpace::init()
{
  if (!pi.impl.pageTableUser.create(&_paddr_pdt, &_vaddr_pdt))
    return false;

  pi.impl.pageTableUser.attachKernel(_vaddr_pdt);
  return true;
}

void *AddressSpace::mmap(void *vaddr, const size_t nr_pages, u16 flags)
{
  void *realVaddr = 0;

  if (!pi.kReserve.check())
    return 0;

  List<PMemArea *> *pmas = pi.physAllocator.getFreePMAS(nr_pages, flags);

  if (!pmas)
    return 0;

  PagingTools::setUp(pmas);

  // mutex lock
  if (vaddr)
    if (_vmas.fitIn((unsigned long) vaddr, nr_pages, false))
      realVaddr = vaddr;

  if (!realVaddr)
    realVaddr = _vmas.findRoom(nr_pages, false);

  if (!realVaddr)
  {
    // mutex unlock
    return 0;
  }

  Pair<Set<VMemArea>::Iterator, bool> ins_res =
    _vmas.insert(VMemArea(pmas, realVaddr, nr_pages));

  if (ins_res.first == _vmas.end())
  {
    // TODO: free PMAs
    // mutex unlock
    return 0;
  }

  if (flags & SHARED)
    (*ins_res.first).setFlags(SHARED);

  unsigned long curVaddr = (unsigned long) realVaddr;
  size_t pmaNrPages;
  size_t nrPages = nr_pages;
  for (List<PMemArea *>::Iterator it = pmas->begin(); it != pmas->end();
      ++it)
  {
    pmaNrPages = (*it)->nrPages();
    if (pmaNrPages > nrPages)
      pmaNrPages = nrPages;

    if (!pi.impl.pageTableUser.add(_vaddr_pdt, (*it)->begin(),
          (void *) curVaddr, pmaNrPages, flags))
      return 0;

    curVaddr += pmaNrPages << 12;
    nrPages -= pmaNrPages;
  }
  // mutex unlock

  return realVaddr;
}

void *AddressSpace::mmap(void *vaddr, void *paddr, const size_t nr_pages,
    u16 flags)
{
  void *realVaddr = 0;

  if (!pi.kReserve.check())
    return 0;

  /*
  PMemArea *pma = _pi->getReserved(paddr, nr_pages);

  if (!pma)
    return 0;

  List<PMemArea *> *pmas = new List<PMemArea *>;
  if (!pmas)
    return 0;

  if (!pmas->push_front(pma))
    return 0;
  */
  // mutex lock
  if (vaddr)
    if (_vmas.fitIn((unsigned long) vaddr, nr_pages, true))
      realVaddr = vaddr;

  if (!realVaddr)
    realVaddr = _vmas.findRoom(nr_pages, true);

  if (!realVaddr)
  {
    // mutex unlock
    return 0;
  }

  Pair<Set<VMemArea>::Iterator, bool> ins_res =
    _vmas.insert(VMemArea(0, realVaddr, nr_pages));

  if (ins_res.first == _vmas.end())
  {
    // TODO: free PMAs
    // mutex unlock
    return 0;
  }

  (*ins_res.first).setFlags(VMemArea::ZONE_RESERVED);
  if (!pi.impl.pageTableUser.add(_vaddr_pdt, paddr, (void *) realVaddr,
        nr_pages, flags))
    return 0;
  // mutex unlock

  return realVaddr;
}

void *AddressSpace::mmap(const AddressSpace &ad, void *vaddr)
{
  (void)vaddr;
  (void)ad;
  return 0;
}

bool AddressSpace::changeRights(void *vaddr, u16 rights)
{
  (void)rights;
  (void)vaddr;
  return true;
}

bool AddressSpace::munmap(void *vaddr)
{
  if (!vaddr)
    return true;

  // mutex lock
  Set<VMemArea>::Iterator it = _vmas.find(VMemArea(0, vaddr, 0x1000));

  if (it == _vmas.end() || !(*it).getPMAS())
    return false;

  if (!pi.impl.pageTableUser.free(_vaddr_pdt, vaddr, (*it).nrPages()))
    return false;

  if ((*it).getFlag(VMemArea::ZONE_RESERVED))
  {
    // TODO
  }
  else
  {
    if (!pi.physAllocator.setFreePMAS((*it).getPMAS()))
      return false;
    delete (*it).getPMAS();
  }

  _vmas.erase(it);
  // mutex unlock
  return true;
}

void *KernelAddressSpace::mmap(void *vaddr, const size_t nr_pages,
    u16 flags)
{
  void *realVaddr = 0;

  if (flags & CRITICAL && nr_pages == 1)
    return pi.kReserve.get();
  else
  {
    if (!pi.kReserve.check())
      return 0;

    List<PMemArea *> *pmas = pi.physAllocator.getFreePMAS(nr_pages, flags);

    if (!pmas)
      return 0;

    PagingTools::setUp(pmas);

    pi.kASInternal.lock.lock();
    if (vaddr &&
        pi.kASInternal.kernelVMAS.fitIn((unsigned long) vaddr, nr_pages, true))
      realVaddr = vaddr;

    if (!realVaddr)
      realVaddr = pi.kASInternal.kernelVMAS.findRoom(nr_pages, true);

    if (!realVaddr)
    {
      pi.kASInternal.lock.unlock();
      return 0;
    }

    Pair<Set<VMemArea>::Iterator, bool> ins_res =
      pi.kASInternal.kernelVMAS.insert(VMemArea(pmas, realVaddr, nr_pages));

    if (ins_res.first == pi.kASInternal.kernelVMAS.end())
    {
      // TODO: free PMAs
      pi.kASInternal.lock.unlock();
      return 0;
    }

    unsigned long curVaddr = (unsigned long) realVaddr;
    size_t pmaNrPages;
    size_t nrPages = nr_pages;
    for (List<PMemArea *>::Iterator it = pmas->begin(); it != pmas->end();
        ++it)
    {
      pmaNrPages = (*it)->nrPages();
      if (pmaNrPages > nrPages)
        pmaNrPages = nrPages;

      pi.impl.pageTableKernel.add((*it)->begin(), (void *) curVaddr,
          pmaNrPages, flags);

      curVaddr += pmaNrPages << 12;
      nrPages -= pmaNrPages;
    }
    pi.kASInternal.lock.unlock();
  }

  return realVaddr;
}

void *KernelAddressSpace::mmap(void *vaddr, void *paddr,
    const size_t nr_pages, u16 flags)
{
  void *realVaddr = 0;

  if (!pi.kReserve.check())
    return 0;
  /*
  PMemArea *pma = _pi->getReserved(paddr, nr_pages);

  if (!pma)
    return 0;

  List<PMemArea *> *pmas = new List<PMemArea *>;
  if (!pmas)
    return 0;

  if (!pmas->push_front(pma))
    return 0;
  */
  pi.kASInternal.lock.lock();
  if (vaddr)
    if (pi.kASInternal.kernelVMAS.fitIn((unsigned long) vaddr, nr_pages, true))
      realVaddr = vaddr;

  if (!realVaddr)
    realVaddr = pi.kASInternal.kernelVMAS.findRoom(nr_pages, true);

  if (!realVaddr)
  {
    pi.kASInternal.lock.unlock();
    return 0;
  }

  Pair<Set<VMemArea>::Iterator, bool> ins_res =
    pi.kASInternal.kernelVMAS.insert(VMemArea(0, realVaddr, nr_pages));

  if (ins_res.first == pi.kASInternal.kernelVMAS.end())
  {
    // TODO: free PMAs
    pi.kASInternal.lock.unlock();
    return 0;
  }

  (*ins_res.first).setFlags(VMemArea::ZONE_RESERVED);
  pi.impl.pageTableKernel.add(paddr, (void *) realVaddr, nr_pages, flags);
  pi.kASInternal.lock.unlock();

  return realVaddr;
}

void *KernelAddressSpace::mmap(const AddressSpace &ad, void *vaddr)
{
  (void)ad;
  (void)vaddr;
  return 0;
}

bool KernelAddressSpace::changeRights(void *vaddr, u16 rights)
{
  (void)rights;
  (void)vaddr;
  return true;
}

bool KernelAddressSpace::munmap(void *vaddr)
{
  bool reserved;
  if (!vaddr)
    return true;

  pi.kASInternal.lock.lock();
  Set<VMemArea>::Iterator it = pi.kASInternal.kernelVMAS.find(
      VMemArea(0, vaddr, 0x1000));

  if (it == pi.kASInternal.kernelVMAS.end() || !(*it).getPMAS())
  {
    pi.kASInternal.lock.unlock();
    return false;
  }

  pi.impl.pageTableKernel.free(vaddr, (*it).nrPages());
  pi.kASInternal.kernelVMAS.erase(it);

  reserved = (*it).getFlag(VMemArea::ZONE_RESERVED);
  List<PMemArea *> *pmas = (*it).getPMAS();

  pi.kASInternal.lock.unlock();

  if (!pmas)
    return false;

  if (reserved)
  {
    // TODO
  }
  else
  {
    if (!pi.physAllocator.setFreePMAS(pmas))
      return false;
    delete (*it).getPMAS();
  }

  return true;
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
