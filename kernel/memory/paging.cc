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

bool AddressSpace::init()
{
  if (!_pi->pageTables_create(&_paddr_pdt, &_vaddr_pdt))
    return false;

  _pi->pageTables_attachKernel(_vaddr_pdt);
  return true;
}

void *AddressSpace::mmap(void *vaddr, const size_t nr_pages, u16 flags)
{
  void *realVaddr = 0;

  if (!Paging::checkReserve())
    return 0;

  List<PMemArea *> *pmas = _pi->getFreePMAS(nr_pages, flags);

  if (!pmas)
    return 0;

  _pi->setUp(pmas);

  // spin lock
  if (vaddr)
    if (_pi->fitInAD(_vmas, (unsigned long) vaddr, nr_pages, false))
      realVaddr = vaddr;

  if (!realVaddr)
    realVaddr = _pi->findInAD(_vmas, nr_pages, false);

  if (!realVaddr)
  {
    // spin unlock
    return 0;
  }

  Pair<Set<VMemArea>::Iterator, bool> ins_res =
    _vmas.insert(VMemArea(pmas, realVaddr, nr_pages));

  if (ins_res.first == _vmas.end())
  {
    // TODO: free PMAs
    // spin unlock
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

    if (!_pi->pageTables_add(_vaddr_pdt, (*it)->begin(), (void *) curVaddr,
          pmaNrPages, flags))
      return 0;

    curVaddr += pmaNrPages << 12;
    nrPages -= pmaNrPages;
  }
  // spin unlock

  return realVaddr;
}

void *AddressSpace::mmap(void *vaddr, void *paddr, const size_t nr_pages,
    u16 flags)
{
  void *realVaddr = 0;

  if (!Paging::checkReserve())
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
  // spin lock
  if (vaddr)
    if (_pi->fitInAD(_vmas, (unsigned long) vaddr, nr_pages, true))
      realVaddr = vaddr;

  if (!realVaddr)
    realVaddr = _pi->findInAD(_vmas, nr_pages, true);

  if (!realVaddr)
  {
    // spin unlock
    return 0;
  }

  Pair<Set<VMemArea>::Iterator, bool> ins_res =
    _vmas.insert(VMemArea(0, realVaddr, nr_pages));

  if (ins_res.first == _vmas.end())
  {
    // TODO: free PMAs
    // spin unlock
    return 0;
  }

  (*ins_res.first).setFlags(VMemArea::ZONE_RESERVED);
  if (!_pi->pageTables_add(_vaddr_pdt, paddr, (void *) realVaddr, nr_pages,
        flags))
    return 0;
  // spin unlock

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

  // spin lock
  Set<VMemArea>::Iterator it = _vmas.find(VMemArea(0, vaddr, 0x1000));

  if (it == _vmas.end() || !(*it).getPMAS())
    return false;


  size_t pmaNrPages;
  size_t nrPages = (*it).nrPages();
  for (List<PMemArea *>::Iterator pma_it = (*it).getPMAS()->begin();
      pma_it != (*it).getPMAS()->end(); ++pma_it)
  {
    pmaNrPages = (*pma_it)->nrPages();
    if (pmaNrPages > nrPages)
      pmaNrPages = nrPages;

    if (!_pi->pageTables_free(_vaddr_pdt, (*pma_it)->begin(), pmaNrPages))
      return false;

    nrPages -= pmaNrPages;
  }

  if (!_pi->pageTables_free(_vaddr_pdt, vaddr, (*it).nrPages()))
    return false;

  if ((*it).getFlag(VMemArea::ZONE_RESERVED))
  {
    // TODO
  }
  else
  {
    if (!_pi->setFreePMAS((*it).getPMAS()))
      return false;
    delete (*it).getPMAS();
  }

  _vmas.erase(it);
  // spin unlock
  return true;
}

AddressSpace::AddressSpace(PagingInternal *pi)
  : _pi(pi)
{ }

void *KernelAddressSpace::mmap(void *vaddr, const size_t nr_pages,
    u16 flags)
{
  void *realVaddr = 0;

  if (flags & CRITICAL && nr_pages == 1)
    return _pi->kernelReserve.get();
  else
  {
    if (!Paging::checkReserve())
      return 0;

    List<PMemArea *> *pmas = _pi->getFreePMAS(nr_pages, flags);

    if (!pmas)
      return 0;

    _pi->setUp(pmas);

    // spin lock
    if (vaddr)
      if (_pi->fitInAD(_pi->kernelVMAS, (unsigned long) vaddr, nr_pages, true))
        realVaddr = vaddr;

    if (!realVaddr)
      realVaddr = _pi->findInAD(_pi->kernelVMAS, nr_pages, true);

    if (!realVaddr)
    {
      // spin unlock
      return 0;
    }

    Pair<Set<VMemArea>::Iterator, bool> ins_res =
      _pi->kernelVMAS.insert(VMemArea(pmas, realVaddr, nr_pages));

    if (ins_res.first == _pi->kernelVMAS.end())
    {
      // TODO: free PMAs
      // spin unlock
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

      _pi->pageTablesKernel_add((*it)->begin(), (void *) curVaddr,
          pmaNrPages, flags);

      curVaddr += pmaNrPages << 12;
      nrPages -= pmaNrPages;
    }
    // spin unlock
  }

  return realVaddr;
}

void *KernelAddressSpace::mmap(void *vaddr, void *paddr,
    const size_t nr_pages, u16 flags)
{
  void *realVaddr = 0;

  if (!Paging::checkReserve())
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
  // spin lock
  if (vaddr)
    if (_pi->fitInAD(_pi->kernelVMAS, (unsigned long) vaddr, nr_pages, true))
      realVaddr = vaddr;

  if (!realVaddr)
    realVaddr = _pi->findInAD(_pi->kernelVMAS, nr_pages, true);

  if (!realVaddr)
  {
    // spin unlock
    return 0;
  }

  Pair<Set<VMemArea>::Iterator, bool> ins_res =
    _pi->kernelVMAS.insert(VMemArea(0, realVaddr, nr_pages));

  if (ins_res.first == _pi->kernelVMAS.end())
  {
    // TODO: free PMAs
    // spin unlock
    return 0;
  }

  (*ins_res.first).setFlags(VMemArea::ZONE_RESERVED);
  _pi->pageTablesKernel_add(paddr, (void *) realVaddr, nr_pages, flags);
  // spin unlock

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
  if (!vaddr)
    return true;

  // spin lock
  Set<VMemArea>::Iterator it = _pi->kernelVMAS.find(VMemArea(0, vaddr,
        0x1000));

  if (it == _pi->kernelVMAS.end() || !(*it).getPMAS())
    return false;

  _pi->pageTablesKernel_free(vaddr, (*it).nrPages());

  if ((*it).getFlag(VMemArea::ZONE_RESERVED))
  {
    // TODO
  }
  else
  {
    if (!_pi->setFreePMAS((*it).getPMAS()))
      return false;
    delete (*it).getPMAS();
  }

  _pi->kernelVMAS.erase(it);
  // spin unlock
  return true;
}

bool Paging::checkReserve()
{
  long reserveStatus = _pi->kernelReserve.status();
  List<PMemArea *> *pmas;

  if (reserveStatus > 0)
  {
    pmas = _pi->getFreePMAS(reserveStatus, ZONE_NORMAL);

    if (!pmas)
      return false;

    // spin lock
    void *addr = _pi->findInAD(_pi->kernelVMAS, reserveStatus, true);

    if (!addr)
    {
      // spin unlock
      delete pmas;
      return false;
    }

    Pair<Set<VMemArea>::Iterator, bool> ins_res =
      _pi->kernelVMAS.insert(VMemArea(pmas, addr,
            (unsigned long) reserveStatus));

    if (ins_res.first == _pi->kernelVMAS.end())
    {
      // spin unlock
      delete pmas;
      return false;
    }

    unsigned long curVaddr = (unsigned long) addr;
    size_t pmaNrPages;
    size_t nrPages = reserveStatus;
    for (List<PMemArea *>::Iterator it = pmas->begin(); it != pmas->end();
        ++it)
    {
      pmaNrPages = (*it)->nrPages();
      if (pmaNrPages > nrPages)
        pmaNrPages = nrPages;

      _pi->pageTablesKernel_add((*it)->begin(), (void *) curVaddr,
          pmaNrPages, READ | WRITE);

      curVaddr += pmaNrPages << 12;
      nrPages -= pmaNrPages;
    }
    // spin unlock

    if (!_pi->kernelReserve.add(*ins_res.first))
    {
      delete pmas;
      return false;
    }
  }

  return true;
}

}
