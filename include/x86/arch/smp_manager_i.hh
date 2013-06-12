/*
 * File: smp_manager_i.hh
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: Handle SMP on x86 arch
 *
 */

#ifndef SMP_MANAGER_I_HH_
# define SMP_MANAGER_I_HH_

# include <arch/mp.hh>
# include <arch/lapic_manager.hh>
# include <arch_template.hh>

namespace smp
{
  template<typename T>
  class SMPManagerImpl
  {
  };

  template<>
  class SMPManagerImpl<x86>
  {
    public:
      SMPManagerImpl();
      ~SMPManagerImpl();
      void init();

      LAPICManager* lapic_manager;

    private:
      void _wakeAllAPs(u8 bsp_id);
      void _wakeAP(u32 local_apic_id);
  };
}

#endif /* !SMP_MANAGER_I_HH_ */
