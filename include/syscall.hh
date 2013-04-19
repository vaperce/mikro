/*
 * File: syscall.hh
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: Syscalls
 *
 */

#ifndef SYSCALL_HH_
# define SYSCALL_HH_

# define SYSCALL_GATE 0x80

# define SYS_TEST 0

# define SYSCALL_NUMBER (SYS_TEST + 1)

# ifndef ASM_FILE

# include <types.hh>
# include <compiler_tools.hh>

int syscallRegister(size_t nb, void* syscall);
void syscallInit();
extern "C" void syscall_entry();

asmcall int sys_test(int a, int b);

# endif /* !ASM_FILE */

#endif /* !SYSCALL_HH_ */
