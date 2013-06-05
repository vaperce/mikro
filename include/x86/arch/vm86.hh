/**
 * \file vm86.hh
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief Virtual Mode 86 mangement
 */

#ifndef VM86_HH
#define VM86_HH

#include "arch/vm86_macro.hh"
#include "paging.hh"
#include "spinlock.hh"

class VM86
{
  public:
    struct Regs
    {
      u16 di;
      u16 si;
      u16 bp;
      u16 bx;
      u16 dx;
      u16 cx;
      u16 ax;
    };

    static void doInt(Regs *regs, u8 intNum);
    static void clear()
    {
      delete _ad;
      _lock.unlock();
    }

  private:
    static mem::AddressSpace *_ad;
    static Spinlock _lock;
};

#endif /* !VM86_HH */
