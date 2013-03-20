/**
 * \file allocator_internal.cc
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief internal functions needed to allocate memory
 */

#include <allocator_internal.hh>
#include <assert.hh>
#include <paging.hh>

#define FREEBIT 0x8000

KernelAllocator kAllocator;

void KernelAllocator::init()
{
  if (!_list)
  {
    AllocStatus *as = (AllocStatus *) _pageHandler->getPage(0);
    Assert::True(!as);

    as->size = FREEBIT | (0x1000 - sizeof(AllocStatus));
    as->next = 0;
    _list = as;
  }
}

void *KernelAllocator::PageHandlerStart::getPage(u16 flags)
{
  (void)flags;

  if (_curPage > _paddrEnd)
    return 0;

  unsigned long addr = _curPage;
  _curPage += 0x1000;
  _nr_used++;

  return (void *) addr;
}

void *KernelAllocator::PageHandlerKernel::getPage(u16 flags)
{
  return mem::Paging::kernelAD.mmap(0, 1, flags | mem::Paging::READ |
      mem::Paging::WRITE | mem::Paging::ZONE_NORMAL);
}

/*
 * This allocator is really fast developped, dummy and not optimized
 * Moreover it never unmaps any page!!!
 *
 * TODO: anything better
 *
 * Ideas:
 *  - slab allocation behind the allocation
 *  - buddy allocation
 *  - keep it and pray
 */
void *KernelAllocator::allocate(size_t size, u16 flags)
{
  // TODO: change something to respect zones
  Assert::True(!_list);
  /*
   * You can only allocate the size:
   *  - 4080B in 32 bit kernel
   *  - 4072B in 64 bit kernel
   */
  Assert::True(size > 0x1000 - 2 * sizeof(AllocStatus));

  AllocStatus *as = _list;
  unsigned int chunkSize;

  AllocStatus *firstAs = 0;
  unsigned int totSize;

  while (true)
  {
    if (as->size & FREEBIT)
    {
      chunkSize = as->size & ~FREEBIT;

      if (!firstAs || (unsigned int) firstAs >> 12 != (unsigned int) as >> 12)
      {
        firstAs = as;
        totSize = chunkSize;
      }
      else
        totSize += chunkSize + sizeof(AllocStatus);

      if (totSize == size ||
          (totSize > size && chunkSize - size >= sizeof(AllocStatus)))
        return setNew(firstAs, totSize, size);
    }
    else
      firstAs = 0;

    if (!as->next)
      break;

    as = as->next;
  }

  AllocStatus *new_as = (AllocStatus *) _pageHandler->getPage(flags);
  if (!as)
    return 0;

  as->next = new_as;
  return setNew(new_as, 0x1000, size);
}

void KernelAllocator::deallocate(void *p)
{
  if (p)
  {
    AllocStatus *as = (AllocStatus *) p;
    as--;

    as->size |= FREEBIT;
  }
}

void *KernelAllocator::setNew(AllocStatus *as, unsigned int av_size,
    unsigned int size)
{
  if (av_size == size)
  {
    as->size = av_size;
    return (void *) (++as);
  }
  else if (av_size > size)
  {
    AllocStatus *new_as = (AllocStatus *) ((char *) as +
        sizeof(AllocStatus) + size);
    new_as->next = as->next;
    new_as->size = FREEBIT | (av_size - size - sizeof(AllocStatus));

    as->size = size;
    as->next = new_as;
    return (void *) (++as);
  }

  return 0;
}

void *operator new(size_t size, u16 flags)
{
  return kAllocator.allocate(size, flags);
}

void *operator new(size_t size)
{
  return kAllocator.allocate(size, mem::Paging::ZONE_NORMAL);
}

void *operator new[](size_t size)
{
  return kAllocator.allocate(size, mem::Paging::ZONE_NORMAL);
}

void operator delete(void *p)
{
  kAllocator.deallocate(p);
}

void operator delete[](void *p)
{
  kAllocator.deallocate(p);
}
