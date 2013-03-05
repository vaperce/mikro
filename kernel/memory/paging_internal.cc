/**
 * \file paging_internal.cc
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief Paging internal tools
 */

#include <paging_internal.hh>

unsigned int bucketSize[] =
{
  1,
  2,
  4,
  8,
  16,
  32,
  64,
  128,
  256,
  512,
  1024
};

int PMemArea::computeOrder()
{
  u32 nrPages = _paddr_end - _paddr_begin + 1;

  if (nrPages > bucketSize[i])
    return -1;

  for (int i = BUCKETMAX - 1; i > 0; i--)
  {
    if (nrPages > bucketSize[i-1] && nrPages <= bucketSize[i])
      return i;
  }

  return 0;
}

bool ZoneAllocator::init(unsigned long start, size_t nrPages,
    Set<PMemArea> &reserved, Set<PMemArea> &mapped)
{
  _startAddr = start;
  _nrPages = nrPages;

  for (u32 i = BUCKETMAX - 1; i >= 0; i--)
  {
    while (nrPages >= bucketSize[i])
    {
      if (!_buckets[i].pmas.push_back(PMemArea(start, nrPages)))
        return false;

      nrPages -= bucketSize[i];
      start += (bucketSize[i] << 12);
    }

    if (!nrPages)
      break;
  }

  return true;
}

// Never ask for more than MAXPALLOC
bool ZoneAllocator::allocate(size_t nrPages, PMemArea &pma)
{
  Assert::True(nrPages <= bucketSize[i]);
  u32 order = 0;

  for (int i = BUCKETMAX - 1; i > 0; i--)
  {
    if (nrPages > bucketSize[i-1] && nrPages <= bucketSize[i])
    {
      order = i;
      break;
    }

  }

  // spin[order] lock
  if (!_bucket[order].pmas.empty())
  {
    pma = _bucket[order].pmas.pop_front();
    // spin[order] unlock
    return true;
  }
  else
  {
    u32 curOrder = order + 1;
    bool res = false;

    // spin[curOrder] lock
    while (true)
    {
      if (!_bucket[curOrder].pmas.empty())
      {
        if (curOrder == order + 1)
        {
          PMemArea splited;
          split(_bucket[curOrder].pop_front(), pma, splited);
          res = _bucket[curOrder - 1].push_front(splited);
          break;
        }
        else
        {
          PMemArea splited1;
          PMemArea splited2;
          split(_bucket[curOrder].pop_front(), splited1, splited2);

          curOrder--;
          res = _bucket[curOrder - 1].push_front(splited1) &&
            _bucket[curOrder - 1].push_front(splited2);
        }
      }
      else
      {
        if (++curOrder == MAXBUCKET)
          break;

        // spin[curOrder] lock
      }
    }

    for (u32 i = curOrder; i >= order; i--)
      // spin[i] unlock
      ;

    return res;
  }
}

bool ZoneAllocator::deallocate(PMemArea &pma)
{
  // TODO: need to merge??

  // spin lock
  bool res = _buckets[pma.order].pmas.push_back(pma);
  // spin unlock

  return res;
}

void ZoneAllocator::split(PMemArea &from, PMemArea &to1, PMemArea &to2)
{
  unsigned long mid = (unsigned long) from.begin() +
    ((unsigned long) from.end() - (unsigned long) from.begin() + 1) / 2;

  to1 = PMemArea(from.begin(), (void *) (mid - 1));
  to2 = PMemArea((void *) mid, from.end());
}

PMemArea *PagingInternal::getFreePMA(size_t nr_page, bool kernel)
{

}

bool PagingInternal::setFreePMA(void *vaddr)
{

}

void PagingInternal::clearPage(void *page)
{
  unsigned long *data = (unsigned long *page);

  // In compiler, we trust
  for (u32 i = 0; i < 0x1000; i++, data++)
    *data = 0;
}

bool reservedMemory(multiboot_info_t *info, Set<PMemArea> &reserved)
{
  multiboot_memory_map_t *map_entry =
    (multiboot_memory_map_t *) info->mmap_addr;
  u32 nr_entries = info->mmap_length / sizeof (struct multiboot_mmap_entry)

  if (!nr_enrties || (info->flags & MULTIBOOT_INFO_MEM_MAP))
    return false;

  Pair<Set<PhysicalMemoryArea>::Iterator, bool> ins_res;
  for (unsigned int i = 0; i < nr_entries; i++)
  {
    if (map_entry->type != MULTIBOOT_MEMORY_AVAILABLE)
    {
      ins_res = reserved.insert(PhysicalMemoryArea((void *) map_entry->addr,
            (map_entry->len + 1) >> 12));

      if (ins_res == _pmas.end())
        return false;
    }

    map_entry++;
  }

  return true;
}
