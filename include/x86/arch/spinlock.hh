/**
 * \file spinlock.hh
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief Define anything needed to use spinlocks
 */

#ifndef SPINLOCK_HH
#define SPINLOCK_HH

#include "types.hh"
#include "x86_atomic.hh"

class Spinlock
{
  public:
    Spinlock()
    {
      _lock.val = 0;
    }

    void lock()
    {
      ticket_lock buf;
      buf.head = 1;
      buf.tail = 0;

      Atomic::xadd(buf.val, &_lock.val);

      while (true)
      {
        if (buff.queue.head == buff.queue.tail)
          break;

        Atomic::asm_pause();

        buff.queue.head = _lock.queue.head;
      }

      asm_mbarrier();
    }

    void unlock()
    {
      Atomic::inc16(&_lock.queue.tail);
    }

  private:
    union ticket_lock
    {
      u32 val;
      struct
      {
        u16 head;
        u16 tail;
      } queue;
    };

    ticket_lock _lock;
};

#endif /* !SPINLOCK_HH */
