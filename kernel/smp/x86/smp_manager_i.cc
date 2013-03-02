/*
 * File: smp_manager_i.cc 
 * Author: Julien Freche <julien.freche@lse.epita.fr> 
 *
 * Description: Handle SMP on x86 arch
 *
 */

#include <display_manager.hh>

#include <x86/smp_manager_i.hh>

namespace smp
{

SMPManagerX86 manager_x86;
SMPManager* manager = &manager_x86;

void SMPManagerX86::init()
{
  if (! mp_manager.init())
    dsp::kout << "WARN: SMP could not be initialized\n";
}

}
