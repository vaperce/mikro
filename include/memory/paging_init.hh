/**
 * \file paging_init.hh
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief Paging initialization class
 */

#ifndef PAGING_INIT_HH_
#define PAGING_INIT_HH_

#include "memory/phys_allocator.hh"

namespace mem
{
  struct Mapping
  {
    enum MappingFlags
    {
      NONE = 0x0,
      FREEABLE = 0x1,
      SYS_RESERVED = 0x2,
      ZONE_DMA = 0x4,
      KERNEL_RESERVE = 0x8,
      START_ALLOCATOR = 0x10
    };

    size_t paddr;
    u32 nrPages;
    u32 flags;

    size_t vaddr;
  };

  class PagingInit
  {
    public:
      PagingInit(Maping *mappings, u32 nrMappings);

      /* STEP 1 */
      bool initStartAllocator();

      /* STEP 2 */
      /*
       * If reserved zones are only in multiboot use this function
       */
      bool setReserved(multiboot_info_t *info, size_t maxPhysical);
      /*
       * Else set maxAddr (with the following function) and add reserved zones
       * in mappings
       */
      void setMaxAddr(size_t maxAddr)
      {
        _maxAddr = maxAddr;
      }

      /* STEP 3 */
      bool initialMapping();

      /* STEP 4 */
      bool initPhysAllocators(size_t zoneDMAEnd = 0);

      /* STEP 5 */
      bool finalize();

    private:
      Set<PMemArea> _finalMapping;
      size_t _maxAddr;

      Mapping *_mappings;
      u32 _nrMappings;

      Mapping *_startAllocator;
      Mapping *_kernelReserve;

      bool reverseSet(Set<PMemArea> &in, Set<PMemArea> &out, size_t max)
  };

}

#endif /* !PAGING_INIT_HH_ */
