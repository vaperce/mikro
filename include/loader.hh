/*
 * File: loader.hh
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: Minimal binary loader for the kernel
 *
 */

#ifndef LOADER_H_
# define LOADER_H_

# include <elf.h>
# include <paging.hh>

namespace load
{
  void* loadElfFromMem(void* elf, mem::AddressSpace* as);
}

#endif /* !LOADER_H_ */
