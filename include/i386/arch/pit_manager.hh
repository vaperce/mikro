#ifndef PIT_MANAGER_HH_
# define PIT_MANAGER_HH_

# include <arch/irq_manager_i.hh>

# define PIT_CMD_PORT   0x43
# define PIT_CNT1_PORT  0x40
# define PIT_ORG_FREQ   0x1234DE
# define PIT_IRQ        IRQ_VECTOR_PIT

# include <arch/asm.hh>

namespace irq
{
  class PitManager
  {
    public:
      void init();
  };
}

#endif /* PIT_MANAGER_HH_ */
