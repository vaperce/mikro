/*
 * File: syscall_arch.hh
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: x86 specific syscalls
 *
 */

#ifndef SYSCALL_ARCH_HH_
# define SYSCALL_ARCH_HH_

# define SYSCALL_GATE 0x80

# define SYS_IN (SYSCALL_COMMON_LAST + 1)
# define SYS_OUT (SYSCALL_COMMON_LAST + 2)

# define SYSCALL_SPECIFIC_LAST SYS_OUT

# ifndef ASM_FILE

# include <compiler_tools.hh>
# include <arch_template.hh>
# include <types.hh>

namespace syscall
{
  template<typename T>
  class SyscallManagerImpl
  {
  };

  template<>
  class SyscallManagerImpl<i386>
  {
    public:
      void init();
  };
}

extern "C" void syscall_entry();

/* Arch specific syscalls */
__asmcall int sys_in(u16 port, u8 size);
__asmcall int sys_out(u16 port, u32 value, u8 size);

#endif /* !ASM_FILE */

#endif /* !SYSCALL_ARCH_HH_ */
