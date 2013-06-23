#include <arch/pit_manager.hh>
#include <arch/irq_manager_i.hh>
#include <irq_manager.hh>

void default_handler(struct irq::RegsDump*)
{
}

namespace irq
{
  void PitManager::init()
  {
    uint16_t count;

    count = PIT_ORG_FREQ / 100;

    asmf::io::outb(PIT_CMD_PORT, 0x34);
    asmf::io::outb(PIT_CNT1_PORT, count & 0x00FF);
    asmf::io::outb(PIT_CNT1_PORT, count >> 8);

    irq::manager.setHandler(PIT_IRQ, &default_handler);
  }
}
