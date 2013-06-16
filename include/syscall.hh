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

# define SYSCALL_COMMON_LAST SYS_SEND

# include <arch/syscall_i.hh>
# include <config.hh>

# ifdef DEBUG_SYSCALL
#  define SYS_DEBUG (SYSCALL_SPECIFIC_LAST + 1)
#  define SYSCALL_NUMBER (SYSCALL_SPECIFIC_LAST + 2)
# else /* DEBUG_SYSCALL */
#  define SYSCALL_NUMBER (SYSCALL_SPECIFIC_LAST + 1)
# endif /* DEBUG_SYSCALL */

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

      SyscallManagerImpl<ARCH> arch;
  };

  extern SyscallManager manager;
  extern void* table[SYSCALL_NUMBER];
}

/* Begin common syscall list */
void* sys_mmap(void* vaddr, const size_t nrPages, u16 flags);
int sys_munmap(void* vaddr);
int sys_map_change_rights(void* vaddr, u16 flags);
int sys_receive(void* vaddr, size_t size);
int sys_send(size_t pid, void* vaddr, size_t size);
# ifdef DEBUG_SYSCALL
int sys_debug(const char *str);
# endif /* DEBUG_SYSCALL */

#endif /* !SYSCALL_HH_ */
