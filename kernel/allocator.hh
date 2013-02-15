/**
 * \file allocator.hh
 * \author Victor Aperce <vaperce@gmail.com>
 * \brief functions needed to allocate memory
 */

#ifndef ALLOCATOR_HH
#define ALLOCATOR_HH

#include "types.hh"
/**
 * \func operator new
 * \brief define operator new in kernel
 *
 * \param size requested memory size
 * \return NULL if something wrong append, memory address if OK
 */
void *operator new(size_t size);

/**
 * \func operator delete
 * \brief define operator delete in kernel
 *
 * \param p pointer to delete
 */
void operator delete(void *p);

/**
 * \class KernelAllocator
 * \brief Default Kernel Allocator once VM is enabled
 */
class KernelAllocator
{
  /**
   * \func allocate
   * \brief define allocation method
   *
   * \param size requested memory size
   * \return NULL if something wrong append, memory address if OK
   */
  static void *allocate(size_t size)
  {
    return ::operator new(size);
  }

  /**
   * \func deallocate
   * \brief define deallocation method
   *
   * \param p pointer to delete
   */
  static void deallocate(void *p)
  {
    ::operator delete(p);
  }
};

#endif /* !ALLOCATOR_HH */
