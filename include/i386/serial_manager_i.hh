#ifndef SERIAL_MANAGER_I_HH_
# define SERIAL_MANAGER_I_HH_

# define SERIAL_COM_1 0x3F8
# define SERIAL_COM_2 0x2F8
# define SERIAL_COM_3 0x3E8
# define SERIAL_COM_4 0x2E8

# include <x86/io.hh>
# include <serial_manager.hh>
# include <types.hh>

namespace serial
{
  class SerialManagerI386 : public SerialManager
  {
    public:
      SerialManagerI386();
      virtual void writeChar(char c);

    private:
      uint16_t _port;
  };
}
#endif /* SERIAL_MANAGER_I_HH_ */
