/*
 * File: percpu.cc
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: Per cpu variable
 *
 */

#include <paging.hh>
#include <memory_manager.hh>
#include <arch/gdt_manager.hh>

extern "C" char _scpuvar[];
extern "C" char _ecpuvar[];

namespace smp
{
  void initCpuVar()
  {
    int cpuvar_size = (_ecpuvar - _scpuvar);
    int page_nb = mem::tools::length2nrPages(cpuvar_size);
    (void)page_nb;

    // Uncomment these two lines, it will trigger a triple fault
    //void* addr = mem::kernelAD.mmap(0, page_nb, mem::READ | mem::WRITE);
    //(void)addr;

    //memset(addr, 0, cpuvar_size);
    //mem::manager.arch.gdtm.setGate(KERNEL_CPU_DATA, (size_t)addr, page_nb,
    //                               GDT_DATA_ACCESS, 0x1);
    //asmf::regs::set_fs(KERNEL_CPU_DATA_SEL);
  }
}
