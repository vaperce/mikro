/*
 * File: syscall.hh
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: Syscalls
 *
 */

#ifndef SYSCALL_HH_
# define SYSCALL_HH_

# define SYS_TEST 0

# define SYSCALL_COMMON_LAST (SYS_TEST)

# include <arch/syscall_i.hh>

# define SYSCALL_NUMBER (SYSCALL_SPECIFIC_LAST + 1)

# ifndef ASM_FILE

# include <types.hh>
# include <config.hh>
# include <compiler_tools.hh>

namespace syscall
{
  class SyscallManager
  {
    public:
      void init();
      int add(size_t nb, void* syscall);

      SyscallManagerImpl<ARCH_GENERIC> arch;
  };

  extern SyscallManager manager;
}

/* Begin common syscall list */
asmcall int sys_test(int a, int b);

# endif /* !ASM_FILE */

#endif /* !SYSCALL_HH_ */
