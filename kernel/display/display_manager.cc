/*
 * File: display_manager.cc 
 * Author: Julien Freche <julien.freche@lse.epita.fr> 
 *
 * Description: Class that defines stream operators to write on screen
 *
 */

#include <display_manager.hh>
#include <display_writer_generic.hh>

extern DisplayWriterGeneric* dwriter_generic;

namespace dsp
{

DisplayManager kout;
StreamBaseHelper hex(16);
StreamBaseHelper dec(10);
StreamBaseHelper bin(2);

DisplayManager::DisplayManager()
{
}

DisplayManager& DisplayManager::operator<<(const char *s)
{
  unsigned int i = 0;
  for ( ; s[i]; i++)
    dwriter_generic->writeChar(s[i]);

  return *this;
}

DisplayManager& DisplayManager::operator<<(char c)
{
  dwriter_generic->writeChar(c);
  return *this;
}

DisplayManager& DisplayManager::operator<<(StreamBaseHelper& sbh)
{
  _base = sbh.base;
  return *this;
}

DisplayManager& DisplayManager::operator<<(void* ptr)
{
  *this << (size_t)ptr;
  return *this;
}

DisplayManager& DisplayManager::operator<<(size_t val)
{
  char buff[64];
  int i = 62;
  
  if (!val)
  {
    *this << '0';
    return *this;
  }

  for( ; val && i ; --i, val /= _base)
    buff[i] = "0123456789abcdef"[val % _base];
  
  *this << &buff[i+1];

  return *this;
}

DisplayManager& DisplayManager::operator<<(int val)
{
  if (val < 0)
    dwriter_generic->writeChar('-');
  *this << (size_t)val;
  return *this;
}

DisplayManager& DisplayManager::operator<<(unsigned int val)
{
  *this << (size_t)val;
  return *this;
}

}
