/**
 * \file paging_tools.hh
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief Paging internal tools
 */

#ifndef PAGING_TOOLS_HH_
#define PAGING_TOOLS_HH_

#include "memory/phys_allocator.hh"
#include "multiboot.h"
#include "set.hh"

namespace mem
{
  struct PagingTools
  {
    bool reservedMemory(multiboot_info_t *info, Set<PMemArea> &reserved,
        unsigned long &max);
    bool reverseSet(Set<PMemArea> &in, Set<PMemArea> &out,
        unsigned long max);
    bool addStartKernelMapping(const PMemArea &pma, bool freeable,
        Set<PMemArea> &startMapping, unsigned long vaddr = 0);
    bool addStartKernelMappingOnePage(const PMemArea &pma,
        Set<PMemArea> &startMapping, unsigned long vaddr);
    void *bestArea(multiboot_info_t *info, unsigned long after, size_t size);

    static unsigned long divUp(unsigned long dividend, unsigned long divisor)
    {
      return (1 + ((dividend - 1) / divisor));
    }

    static void clearPage(void *page);
    static void setUp(List<PMemArea *> *pmas);
  };
}

#endif /* !PAGING_TOOLS_HH_ */
