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

# define SYSCALL_NUMBER (SYS_TEST + 1)

# ifndef ASM_FILE

# include <types.hh>
# include <compiler_tools.hh>
# include <arch/syscall_arch.hh>

int syscallRegister(size_t nb, void* syscall);
void syscallInit();

asmcall int sys_test(int a, int b);

# endif /* !ASM_FILE */

#endif /* !SYSCALL_HH_ */
