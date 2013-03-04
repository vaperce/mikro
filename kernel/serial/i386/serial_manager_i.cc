#include <i386/serial_manager_i.hh>

namespace serial
{
  SerialManagerI386 manager_i386;
  SerialManager* manager = &manager_i386;

  SerialManagerI386::SerialManagerI386()
  {
  }

#if 0 /* next */
  char SerialManagerI386::readChar()
  {
    char res;
    uint8_t status = 0;

    while(!(status & 0x1))
      INB(_port + 5, status);
    INB(_port, res);
    
    return res;
  }
#endif

  void SerialManagerI386::writeChar(char c)
  {
    u8 status = 0;

    while(!(status & 0x20 ))
      INB(_port + 5, status);
    OUTB(_port, c);
  }
 
}
