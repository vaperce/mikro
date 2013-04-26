/*
 * File: syscall_io.cc
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: In and Out syscalls
 *
 */

#include <types.hh>

int sys_in(u16 port, u32 value, u8 size)
{
  (void)port;
  (void)value;
  (void)size;

  return 0;
}

int sys_out(u16 port, u32 value, u8 size)
{
  (void)port;
  (void)value;
  (void)size;

  return 0;
}
