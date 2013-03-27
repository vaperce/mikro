#include <i386/pit_manager.hh>
#include <arch/irq_manager_i.hh>
#include <irq_manager.hh>

extern "C" void schedule(void);
extern "C" void pit_handle(struct irq::RegsDump *regs)
{
  (void)regs;
  //schedule();
}

namespace irq
{
  void PitManager::init()
  {
    uint16_t count;

    count = PIT_ORG_FREQ / 100;

    OUTB(PIT_CMD_PORT, 0x34);
    OUTB(PIT_CNT1_PORT, count & 0x00FF);
    OUTB(PIT_CNT1_PORT, count >> 8);

    irq::manager.setHandler(PIT_IRQ, &pit_handle);
  }
}
