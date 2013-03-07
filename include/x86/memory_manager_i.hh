/*
 * File: memory_manager.hh 
 * Author: Julien Freche <julien.freche@lse.epita.fr> 
 *
 * Description: Manage memory on x86
 *
 */

#ifndef MEMORY_MANAGER_I_HH_
# define MEMORY_MANAGER_I_HH_

# include <memory_manager.hh>

# include <x86/gdt_manager.hh>

namespace mem
{

  class MemoryManagerX86 : public MemoryManager
  {
    public:
      virtual void init();

    // FIXME: private: make possibility to get it
      GDTManager _gdtm;
  };

}

#endif /* !MEMORY_MANAGER_I_HH_ */
