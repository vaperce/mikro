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

extern "C" void syscall_entry();

#endif /* !SYSCALL_ARCH_HH_ */
