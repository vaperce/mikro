/*
 * File: memory_manager_i.cc 
 * Author: Julien Freche <julien.freche@lse.epita.fr> 
 *
 * Description: Manage memory on x86
 *
 */

#include <logger.hh>

#include <x86/memory_manager_i.hh>

namespace mem
{

MemoryManagerX86 mem_manager_x86;
MemoryManager* manager = &mem_manager_x86;

void MemoryManagerX86::init()
{
  log::info("Memory") << "init";
  _gdtm.initDefaultGDT();
}

}
