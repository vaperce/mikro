/*
 * File: sycall_i.cc
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: Syscall implementation on i386
 *
 */

#include <syscall.hh>
#include <arch/syscall_i.hh>
#include <irq_manager.hh>
#include <arch/irq_manager_i.hh>

namespace syscall
{

void syscallHandler(struct irq::RegsDump* regs)
{
  irq::RegsDumpI386* regsi = reinterpret_cast<struct irq::RegsDumpI386*>(regs);
  size_t syscall_nb = regsi->eax;
  size_t (*syscall)(...) = 0;

  if (syscall_nb >= SYSCALL_NUMBER)
  {
    regsi->eax = -1;
    return;
  }

  syscall = (size_t (*)(...))syscall::table[syscall_nb];

  if (!syscall)
  {
    regsi->eax = -1;
    return;
  }

  // Store pointer in cpu struct
  // cpu::myself::regs = regsi;

  regsi->eax = syscall(regsi->ebx, regsi->ecx, regsi->edx, regsi->esi,
                       regsi->edi, regsi->ebp);

  // Reset pointer
  // cpu::myself::regs = 0;

  return;
}

void SyscallManagerImpl<i386>::init()
{
  irq::manager.setHandler(SYSCALL_GATE, syscallHandler);
  syscall::manager.add(SYS_IN, (void*)sys_in);
  syscall::manager.add(SYS_OUT, (void*)sys_out);
}

}
