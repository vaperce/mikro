#include <test/test_irq.hh>

namespace test
{
  uint32_t __lock_test = 0;

  void TestIRQ::run()
  {
    printer->name("IRQ");
    printer->tab();

    easyIrq();

    easyPic();

    printer->tabEnd();
    printer->end();
  }

  void TestIRQ::easyIrq()
  {
    printer->name("Easy irq");
    printer->msg("not implemented");
  }

  void TestIRQ::easyPic()
  {
    printer->name("Easy pic");
    printer->msg("not implemented");
  }
}
