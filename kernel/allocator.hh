/**
 * \file allocator.hh
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief functions needed to allocate memory
 */

#ifndef ALLOCATOR_HH
#define ALLOCATOR_HH

#include "types.hh"
/**
 * \fn operator new
 * \brief define operator new in kernel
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
