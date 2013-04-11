/**
 * \file kernel_reserve.hh
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief Kernel reserve
 */

#ifndef KERNEL_RESERVE_HH_
#define KERNEL_RESERVE_HH_

#include "memory/virtual_memory.hh"
#include "spinlock.hh"

#define MINRESERVED 42

namespace mem
{
  class KernelReserve
  {
    public:
      KernelReserve()
        : _reserve(0), _nrReserved(0)
      { }

      bool init(void *begin_vaddr, size_t nrPages);
      bool check();
      bool onUnmapKernel(VMemArea &vma);
      bool onUnmapUser(VMemArea &vma);
      long status()
      {
        return MINRESERVED - _nrReserved;
      }

      void *get();

    private:
      struct ReservedPage
      {
        ReservedPage(void *vaddr)
          : vaddr(vaddr), next(0)
        { }

        void *vaddr;
        ReservedPage *next;
      };

      ReservedPage *_reserve;
      size_t _nrReserved;

      SpinlockInt _lock;
  };
}

#endif /* !KERNEL_RESERVE_HH_ */
