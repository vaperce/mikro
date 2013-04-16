/**
 * \file kernel_as_internal.hh
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief Kernel address space internal
 */

#ifndef KERNEL_AS_INTERNAL_HH_
#define KERNEL_AS_INTERNAL_HH_

#include "memory/virtual_memory.hh"
#include "spinlock.hh"

namespace mem
{
  enum KmapFlags
  {
    KMAP_STD = 0x0,
    KMAP_TEMPORARY = 0x1,
    KMAP_NOLOCK = 0x2
  };

  class KernelASInternal
  {
    public:
      bool kmap(void **paddr, void **vaddr, int flags = KMAP_STD);
      bool kunmap(void *vaddr);

      void *temporaryMap(void *paddr);
      void temporaryUnmap(void *vaddr);

      VMemAreas kernelVMAS;
      SpinlockInt lock; // FIXME: mutex???
  };
}

#endif /* !KERNEL_AS_INTERNAL_HH_ */
