/*
 * File: sycall.cc
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: Syscalls
 *
 */

#include <syscall.hh>

extern "C"
{
  void* syscall_table[SYSCALL_NUMBER];
}

namespace syscall
{

SyscallManager manager;

int SyscallManager::add(size_t nb, void* syscall)
{
  if (nb >= SYSCALL_NUMBER)
    return -1;

  syscall_table[nb] = syscall;
  return 1;
}

void SyscallManager::init()
{
  add(SYS_TEST, (void*)sys_test);

  arch.init();
}

}

asmcall int sys_test(int a, int b)
{
  return a + b;
}
