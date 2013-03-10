/**
 * \file allocator.hh
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief functions needed to allocate memory
 */

#ifndef ALLOCATOR_HH
#define ALLOCATOR_HH

#include <types.hh>

enum NewFlags
{
  CRITICAL        = 0x20,
  ZONE_DMA        = 0x40,
  ZONE_KERNEL     = 0x80,
  ZONE_HIGH       = 0xC0,
  ZONE_DONTCARE   = 0x100
};

/**
 * \fn operator new
 * \brief define operator new in kernel
 *
 * \param size requested memory size
 * \param flags requested memory flags
 * \return NULL if something wrong append, memory address if OK
 */
void *operator new(size_t size, u16 flags);

/**
 * \fn operator new
 * \brief define operator new in kernel (Allocate with ZONE_DONTCARE flag only)
 *
 * \param size requested memory size
 * \return NULL if something wrong append, memory address if OK
 */
void *operator new(size_t size);

/**
 * \fn operator delete
 * \brief define operator delete in kernel
 *
 * \param p pointer to delete
 */
void operator delete(void *p);

#endif /* !ALLOCATOR_HH */
