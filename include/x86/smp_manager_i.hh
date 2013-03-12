/*
 * File: smp_manager_i.hh 
 * Author: Julien Freche <julien.freche@lse.epita.fr> 
 *
 * Description: Handle SMP on x86 arch
 *
 */

#ifndef SMP_MANAGER_I_HH_
# define SMP_MANAGER_I_HH_

# include <smp_manager.hh>

# include <x86/mp.hh>
# include <x86/lapic_manager.hh>

namespace smp
{
  class SMPManagerX86 : public SMPManager
  {
    public:
      SMPManagerX86();
      virtual void init();

      MPManager mp_manager;
      LAPICManager lapic_manager;

    private:
      void _wakeAllAPs();
      void _wakeAP(u32 local_apic_id);
  };
}

#endif /* !SMP_MANAGER_I_HH_ */
