/*
 * File: smp_manager_i.cc 
 * Author: Julien Freche <julien.freche@lse.epita.fr> 
 *
 * Description: Handle SMP on x86 arch
 *
 */

#include <logger.hh>

#include <x86/smp_manager_i.hh>

namespace smp
{

SMPManagerX86 manager_x86;
SMPManager* manager = &manager_x86;

void SMPManagerX86::init()
{
  log::info("SMP") << "init";

  if (! mp_manager.init())
    log::err("SMP") << "SMP init fail, continue in mono-processor mode";
  else
    log::info("SMP") << mp_manager.getCpuCount() << " CPU(s) found";

}

}
