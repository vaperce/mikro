#ifndef TEST_MANAGER_HH_
# define TEST_MANAGER_HH_

# include <serial_manager.hh>
# include <display_manager.hh>
# include <cstring.hh>
# include <panic.hh>

namespace test
{
  class TestManager
  {
    public:
      void run();

    private:
      void _run_all();
      void _helloworld();
  };

  extern TestManager *manager;
}

typedef void (test::TestManager::*handler)(void);

#endif /* TEST_MANAGER_HH_ */
