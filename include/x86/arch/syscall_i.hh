/*
 * File: syscall_arch.hh
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: x86 specific syscalls
 *
 */

#ifndef SYSCALL_ARCH_HH_
# define SYSCALL_ARCH_HH_

# include <arch_template.hh>

# define SYSCALL_GATE 0x80

namespace syscall
{
  template<typename T>
  class SyscallManagerImpl
  {
  };

  template<>
  class SyscallManagerImpl<x86>
  {
    public:
      void registerIRQ();
      void init();
  };
}

extern "C" void syscall_entry();

#endif /* !SYSCALL_ARCH_HH_ */
