/*
 * File: sycall_i.cc
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: Syscall implementation on x86
 *
 */

#include <syscall.hh>
#include <arch/syscall_i.hh>

namespace syscall
{

void SyscallManagerImpl<i386>::init()
{
  syscall::manager.add(SYS_IN, (void*)sys_in);
  syscall::manager.add(SYS_OUT, (void*)sys_out);
}

}
