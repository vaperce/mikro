/*
 * File: acpi_rsdt.cc 
 * Author: Julien Freche <julien.freche@lse.epita.fr> 
 *
 * Description: Root System Descriptor Table
 *
 */

#include <paging.hh>

#include <x86/acpi_rsdt.hh>

namespace acpi
{

RSDTManager rsdt;

RSDTManager::~RSDTManager()
{
  release();
}

void RSDTManager::init(void* addr)
{
  _page_addr = mem::kernelAD.mmap(0, mem::alignOnPage(addr), 1, mem::READ);
  u32 offset = (char*)addr - (char*)mem::alignOnPage(addr);
  _rsdt_ptr = reinterpret_cast<struct Rsdt*>((char*)_page_addr + offset);
}

void RSDTManager::release()
{
  mem::kernelAD.munmap(_page_addr);
  _page_addr = 0;
  _rsdt_ptr = 0;
}

}
