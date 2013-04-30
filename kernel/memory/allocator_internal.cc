/**
 * \file allocator_internal.cc
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief internal functions needed to allocate memory
 */

#include <allocator_internal.hh>
#include <errors.hh>
#include <paging.hh>

#define FREE_BIT 0x40
#define MULTIPLE_PAGE_BIT 0x80

KernelAllocator kAllocator;

u32 bucketSize[] =
{
  32 - 1
  64 - 1,
  128 - 1,
  256 - 1,
  512 - 1,
  1024 - 1,
  2048 - 1,
  4096 - 1,
};

void KernelAllocator::init()
{
  for (u32 i = 0; i < KALLOC_MAXBUCKET; i++)
    _buckets[i] = 0;
}

void *KernelAllocator::PageHandlerStart::getPages(size_t nrPages, u16 flags)
{
  (void)flags;

  if (_curPage > _paddrEnd || _curPage + ((nrPages - 1) << 12) > _paddrEnd)
    return 0;

  size_t addr = _curPage;
  _curPage += (nrPages << 12);
  _nr_used += nrPages;

  return (void *) addr;
}

void *KernelAllocator::PageHandlerKernel::getPages(size_t nrPages, u16 flags)
{
  assert(flags & mem::ZONE_DMA);

  return mem::kernelAD.mmap(0, nrPages, flags | mem::READ | mem::WRITE);
}

// Alloc return address is always aligned on 32 bits
void *KernelAllocator::allocate(size_t size, u16 flags)
{
  const size_t maxAlloc =
    ((mem::StdAllocator::bucketSize[PALLOC_MAXBUCKET - 1]) << 12) - 1;
  assert(size > maxAlloc);

  void *res;

  if (size > bucketSize[KALLOC_MAXBUCKET - 1])
  {
    /* >= 1 page => directly allocate pages */
    res = _pageHandler->getPages(mem::tools::length2nrPages(size + 1), flags);
    if (res)
    {
      u32 *flag;
      flag = (u32 *) res;
      *flag = MULTIPLE_PAGE_BIT;

      res = (void *) ++flag;
    }
  }
  else
  {
    /* < 1 page => try to find some room */
    u8 order = 0;

    for (int i = KALLOC_MAXBUCKET - 2; i >= 0; i--)
      if (size > bucketSize[i])
      {
        order = i + 1;
        break;
      }

    res = buketAlloc(order, flags);
  }

  return res;
}

void KernelAllocator::deallocate(void *p)
{
  if (!p)
    return;

  u32 *flag = p;
  flag--;

  if (*flag & FREE_BIT)
    return;

  if (*flag & MULTIPLE_PAGE_BIT)
    /* >= 1 page => directly deallocate pages */
    _pageHandler->leavePages((void *) flag);
  else
    /* < 1 page => set free */
    bucketDealloc((void *) flag);
}

void *KernelAllocator::bucketAlloc(u8 order, u16 flags)
{
  void *res;

  if (_bucket[order])
  {
    res = _bucket[order];

    u32 *flag = (u32 *) res;
    *flag = order;
    res = (void *) ++flag;

    _bucket[order] = (void *) *((size_t *) res);
  }
  else
  {
    u8 curOrder = order + 1;

    while (true)
    {
      assert(!(curOrder > order));

      if (_bucket[curOrder])
      {
        if (curOrder == order + 1)
        {
          res = _bucket[curOrder];
          u32 *flag = (u32 *) res;
          *flag = order;
          res = (void *) ++flag;

          char *split = (char *) res + bucketSize[order] + 1;
          flag = (u32 *) split;
          *flag = order | FREE_BIT;

          size_t *next = (size_t *) ++flag;
          _bucket[order + 1] = *((size_t *) res);

          *next = (size_t) _bucket[order];
          _bucket[order] = (void *) split;

          break;
        }
        else
        {
          curOrder--;

          void *split1 = _bucket[curOrder];
          u32 *flag = (u32 *) split1;
          *flag = curOrder | FREE_BIT;

          size_t *next1 = (size_t *) ++flag;

          char *split2 = (char *) split1 + bucketSize[curOrder] + 1;
          flag = (u32 *) split2;
          *flag = curOrder | FREE_BIT;

          size_t *next2 = (size_t *) ++flag;

          _bucket[curOrder + 1] = *next1;

          *next2 = (size_t) _bucket[curOrder];
          *next1 = (size_t) split2;

          _bucket[curOrder] = split1;
        }
      }
      else if (curOrder == KALLOC_MAXBUCKET - 1)
      {
        u32 *newPage = _pageHandler->getPages(1, flags);
        if (!newPage)
          return 0;

        size_t *next = (size_t *) ++newPage;
        *next = 0;

        _bucket[curOrder] = (void *) newPage;
      }
      else
        curOrder++;
    }
  }

  return res;
}

void KernelAllocator::bucketDealloc(void *p)
{
  u8 curOrder = *((u32 *) p);
  void *cur = p;

  while (true)
  {
    u32 *buddy = (void *) ((size_t) cur ^ bucketSize[curOrder]);
    if (*buddy & FREE_BIT)
    {
      
    }
    else
      break;

  }
}

void *operator new(size_t size, u16 flags)
{
  return kAllocator.allocate(size, flags);
}

void *operator new(size_t size)
{
  return kAllocator.allocate(size, mem::ZONE_NORMAL);
}

void *operator new[](size_t size)
{
  return kAllocator.allocate(size, mem::ZONE_NORMAL);
}

void operator delete(void *p)
{
  kAllocator.deallocate(p);
}

void operator delete[](void *p)
{
  kAllocator.deallocate(p);
}
