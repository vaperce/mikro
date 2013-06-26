#include <arch/pit_manager.hh>
#include <irq_manager.hh>
#include <arch/irq_manager_i.hh>
#include <arch/asm.hh>

namespace time
{
  void PitManager::initPeriodic()
  {
    uint16_t count;

    count = PIT_ORG_FREQ / 100;

    asmf::io::outb(PIT_CMD_PORT, PIT_CNT_BINARY | PIT_MODE_RATE_GEN
                                 | PIT_CNT_SET_LSB_MSB | PIT_CNT1);
    asmf::io::outb(PIT_CNT1_PORT, count & 0x00FF);
    asmf::io::outb(PIT_CNT1_PORT, count >> 8);

    // Unmask related IRQ, this should not be necessary for IOAPIC
    // but it is required for the PIC
    irq::InterruptFromController* ic = static_cast<irq::InterruptFromController*>
                                        (irq::manager.getInterrupt(IRQ_VECTOR_PIT));
    ic->controller->unmask(IRQ_VECTOR_PIT);
  }
}
