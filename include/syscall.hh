/*
 * File: syscall.hh
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: Syscalls
 *
 */

#ifndef SYSCALL_HH_
# define SYSCALL_HH_

# define SYS_MMAP 0
# define SYS_MUNMAP 1
# define SYS_MAP_CHANGE_RIGHTS 2
# define SYS_RECEIVE 3
# define SYS_SEND 4

# define SYSCALL_COMMON_LAST (SYS_MAP_CHANGE_RIGHTS)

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
__asmcall void* sys_mmap(void* vaddr, const size_t nrPages, u16 flags);
__asmcall int sys_munmap(void* vaddr);
__asmcall int sys_map_change_rights(void* vaddr, u16 flags);
__asmcall int sys_receive(void* vaddr, size_t size);
__asmcall int sys_send(size_t pid, void* vaddr, size_t size);

# endif /* !ASM_FILE */

#endif /* !SYSCALL_HH_ */
