/**
 * \file task_i.hh
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief Task implementation for i386
 */

#ifndef TASK_I_HH_
#define TASK_I_HH_

#include "irq_manager.hh"
#include "arch_template.hh"
#include "paging.hh"

namespace task
{

  template<typename T>
  struct TaskImpl
  {
  };

  template<>
  struct TaskImpl<i386>
  {
    TaskImpl<i386>(uint32_t entry);
    bool init(mem::AddressSpace *as);

    void save(irq::RegsDump *curDump);
    void restore(mem::AddressSpace* as, irq::RegsDump *curDump);
    void gotoUser(mem::AddressSpace* as);

    void setReturn(size_t val)
    {
      regs.eax = val;
    }

    size_t getReturn()
    {
      return regs.eax;
    }

    /* Register Dump */
    irq::RegsDumpI386 regs;
  };

}

#endif /* !TASK_I_HH_ */
