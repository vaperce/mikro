#include <test_manager.hh>

namespace test
{
  TestManager manager_all;
  TestManager *manager = &manager_all;

  void TestManager::run()
  {
    char line[512];
    int  i = 0;

    serial::manager->init(serial::COM_1);
    dsp::dwriter = serial::manager;


    while (1)
    {
      i = 0;
      line[0] = 0;
      dsp::kout << ">";


      while (1)
      {
        serial::manager->read(serial::COM_1, line + i++, 1);
        if (line[i - 1] == '\n')
          break;
        if (i == 511)
          err::panic("Commande Buffer Overflow");
      }
      line[i - 1] = 0;
    
      if (!strcmp("all", line))
        _run_all();
      else
        dsp::kout << "Bad cmd: [" << line << "]\n";
    }

  }

  void TestManager::_run_all()
  {
    _helloworld();
  }

  void TestManager::_helloworld()
  {
    dsp::kout << "HelloWorld\n";
  }
}
