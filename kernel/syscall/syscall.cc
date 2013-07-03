/*
 * File: sycall.cc
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: Syscalls
 *
 */

#include <cpu.hh>
#include <logger.hh>
#include <syscall.hh>

namespace syscall
{

void* table[SYSCALL_NUMBER];

SyscallManager manager;

int SyscallManager::add(size_t nb, void* syscall)
{
  if (nb >= SYSCALL_NUMBER)
    return -1;

  table[nb] = syscall;
  return 1;
}

void SyscallManager::init()
{
  for (int i = 0; i < SYSCALL_NUMBER; i++)
    table[i] = 0;
  add(SYS_MMAP, (void*)sys_mmap);
  add(SYS_MMAP_PHYS, (void*)sys_mmap_phys);
  add(SYS_MUNMAP, (void*)sys_munmap);
  add(SYS_MAP_CHANGE_RIGHTS, (void*)sys_map_change_rights);
  add(SYS_MAP_CHANGE_RIGHTS, (void*)sys_map_change_rights);
  add(SYS_RECEIVE, (void*)sys_receive);
  add(SYS_SEND, (void*)sys_send);

#ifdef DEBUG_SYSCALL
  add(SYS_DEBUG, (void*)sys_debug);
#endif /* DEBUG_SYSCALL */

  arch.init();
}

}

#ifdef DEBUG_SYSCALL
int sys_debug(const char *str)
{
  log::debug("USER") << "PID " << cpu::myself->current_task->getPid()
    << " says: " << str;

  return 0;
}
#endif /* DEBUG_SYSCALL */


