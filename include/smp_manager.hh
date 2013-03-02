/*
 * File: smp_manager.hh 
 * Author: Julien Freche <julien.freche@lse.epita.fr> 
 *
 * Description: Abstract SMP manager
 *
 */

#ifndef SMP_MANAGER_HH_
# define SMP_MANAGER_HH_

namespace smp
{
  class SMPManager
  {
    public:
      virtual void init() = 0;
  };

  extern SMPManager* manager;
}

#endif /* !SMP_MANAGER_HH_ */
