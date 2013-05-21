/*
 * File: sycall.cc
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: Syscalls
 *
 */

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
  add(SYS_MUNMAP, (void*)sys_munmap);
  add(SYS_MAP_CHANGE_RIGHTS, (void*)sys_map_change_rights);

  arch.init();
}

}
