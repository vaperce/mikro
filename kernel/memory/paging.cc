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

void *AddressSpace::mmap(void *vaddr, const size_t nr_pages, u16 flags)
{
  (void)nr_pages;
  (void)vaddr;
  (void)flags;
  return 0;
}

void *AddressSpace::mmap(void *vaddr, void *paddr,
    const size_t nr_pages, u16 flags)
{
  (void)paddr;
  (void)vaddr;
  (void)nr_pages;
  (void)flags;
  return 0;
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
  (void)vaddr;
  _pi = 0;
  _vaddr_pdt = 0;
  _paddr_pdt = 0;

  return true;
}

AddressSpace::AddressSpace(PagingInternal *pi)
  : _pi(pi)
{ }

void *KernelAddressSpace::mmap(void *vaddr, const size_t nr_pages,
    u16 flags)
{
  void *realVaddr = 0;

  if (flags & Paging::CRITICAL && nr_pages == 1)
    return _pi->kernelReserve.get();
  else
  {
    if (!checkReserve())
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
    for (List<PMemArea *>::Iterator it = pmas->begin(); it != pmas->end();
        ++it)
    {
      _pi->pageTables_add(0, (*it)->begin(), (void *) curVaddr,
          (*it)->nrPages(), flags, true);

      curVaddr += (*it)->nrPages() << 12;
    }
    // spin unlock
  }

  return realVaddr;
}

void *KernelAddressSpace::mmap(void *vaddr, void *paddr,
    const size_t nr_pages, u16 flags)
{
  void *realVaddr = 0;

  if (!checkReserve())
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

  _pi->pageTables_add(0, paddr, (void *) realVaddr, nr_pages, flags, true);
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

  Set<VMemArea>::Iterator it = _pi->kernelVMAS.find(VMemArea(0, vaddr,
        0x1000));
  if (it == _pi->kernelVMAS.end())
    return false;

  return true;
}

bool KernelAddressSpace::checkReserve()
{
  long reserveStatus = _pi->kernelReserve.status();
  List<PMemArea *> *pmas;

  if (reserveStatus > 0)
  {
    pmas = _pi->getFreePMAS(reserveStatus, Paging::ZONE_NORMAL);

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
    for (List<PMemArea *>::Iterator it = pmas->begin(); it != pmas->end();
        ++it)
    {
      _pi->pageTables_add(0, (*it)->begin(), (void *) curVaddr,
          (*it)->nrPages(), Paging::READ | Paging::WRITE | Paging::KERNEL,
          true);

      curVaddr += (*it)->nrPages() << 12;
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
