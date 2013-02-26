/*
 * File: memory_manager.hh 
 * Author: Julien Freche <julien.freche@lse.epita.fr> 
 *
 * Description: Arch independant class that manages memory
 *
 */

#ifndef MEMORY_MANAGER_HH_
# define MEMORY_MANAGER_HH_

namespace mem
{

  class MemoryManager
  {
    public:
      virtual void init() = 0;
  };

  extern MemoryManager* manager;
}

#endif /* !MEMORY_MANAGER_HH_ */
