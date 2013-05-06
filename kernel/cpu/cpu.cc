/*
 * File: cpu.cc
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: Useful informations about a CPU
 *
 */

#include <cpu.hh>

namespace cpu
{

CPU* __percpu myself;

CPU::CPU(u32 i)
  : id (i),
    current_task (0)
{
}

CPU::CPU()
  : CPU(0)
{
}

}
