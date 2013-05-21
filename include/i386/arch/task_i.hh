/**
 * \file task_i.hh
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief Task implementation for i386
 */

#ifndef TASK_I_HH_
#define TASK_I_HH_

#include "arch/irq_manager_i.hh"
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
    TaskImpl<i386>(mem::AddressSpace *as, uint32_t entry);

    void setReturn(size_t val)
    {
      regs.eax = val;
    }

    size_t getReturn()
    {
      return regs.eax;
    }

    /* Register Dump */
    irq::RegsDumpI386   regs;

    /* Memory */
    uint32_t            esp0;
  };

}

#endif /* !TASK_I_HH_ */
