#include <arch/pit_manager.hh>
#include <arch/irq_manager_i.hh>
#include <arch/asm.hh>

namespace time
{
  void PitManager::initPeriodic()
  {
    uint16_t count;

    count = PIT_ORG_FREQ / 100;

    asmf::io::outb(PIT_CMD_PORT, 0x34);
    asmf::io::outb(PIT_CNT1_PORT, count & 0x00FF);
    asmf::io::outb(PIT_CNT1_PORT, count >> 8);
  }
}
