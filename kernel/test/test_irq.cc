#include <test/test_irq.hh>

namespace test
{
  uint32_t __lock_test = 0;

  void TestIRQ::run()
  {
    TEST_NAME("IRQ");
    TEST_TAB;

    easyIrq();

    easyPic();

    TEST_TAB_END;
    TEST_END;
  }

  void TestIRQ::easyIrq()
  {
    TEST_NAME("Easy irq");
    TEST_MSG("not implemented");
  }

  void TestIRQ::easyPic()
  {
    TEST_NAME("Easy pic");
    TEST_MSG("not implemented");
  }
}
