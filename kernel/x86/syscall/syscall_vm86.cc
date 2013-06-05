/**
 * \file syscall_vm86.cc
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief vm86 syscall
 */

#include "arch/syscall_i.hh"
#include "arch/vm86.hh"

/*
 * HELPER ON ARGUMENTS
 *  - a1: 0-15:  di
 *        15-31: si
 *  - a2: 0-15:  bp
 *        15-31: bx
 *  - a3: 0-15:  dx
 *        15-31: cx
 *  - a4: 0-15:  ax
 *        15-23: interrupt number
 */

int sys_vm86(u32 a1, u32 a2, u32 a3, u32 a4)
{
  VM86::Regs regs;
  regs.di = a1 & 0xFF;
  regs.si = a1 >> 8;
  regs.bp = a2 & 0xFF;
  regs.bx = a2 >> 8;
  regs.dx = a3 & 0xFF;
  regs.cx = a3 >> 8;
  regs.ax = a4 & 0xFF;

  u8 intNum = a4 >> 8;

  VM86::doInt(&regs, intNum);

  return -1; // Error
}
