/**
 * \file kernel_as_internal.hh
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief Kernel address space internal
 */

#ifndef KERNEL_AS_INTERNAL_HH_
#define KERNEL_AS_INTERNAL_HH_

#include "memory/virtual_memory.hh"

namespace mem
{
  class KernelASInternal
  {
    public:
      bool kmap(void **paddr, void **vaddr, bool temporary = false);
      bool kunmap(void *vaddr);

      void *temporaryMap(void *paddr);
      void temporaryUnmap(void *vaddr);

      VMemAreas kernelVMAS;
      // Spin lock
  };
}

#endif /* !KERNEL_AS_INTERNAL_HH_ */
