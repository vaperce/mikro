/*
 * File: console.cc
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: Class that displays objects on screen
 *
 */

#include <io.hh>
#include <console.hh>

namespace mko
{

/* Global Objects */
KOutputStream kout;
StreamBaseHelper hex(16);
StreamBaseHelper dec(10);

KOutputStream::KOutputStream()
  : _video_mem ((char*)0xb8000),
    _cursor_c (0),
    _cursor_l (0),
    _attr (DEFAULT_ATTR),
    _base (10)
{
  _move_cursor();
  _clear_screen ();
}

KOutputStream& KOutputStream::operator<<(const char *s)
{
  unsigned int i = 0;
  for ( ; s[i]; i++)
    _display_char(s[i]);

  return *this;
}

KOutputStream& KOutputStream::operator<<(char c)
{
  _display_char(c);
  return *this;
}

KOutputStream& KOutputStream::operator<<(StreamBaseHelper& sbh)
{
  _base = sbh.base;
  return *this;
}

KOutputStream& KOutputStream::operator<<(void* ptr)
{
  *this << (size_t)ptr;
  return *this;
}

KOutputStream& KOutputStream::operator<<(unsigned long val)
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

KOutputStream& KOutputStream::operator<<(int val)
{
  if (val < 0)
    _display_char('-');
  *this << (size_t)val;
  return *this;
}

KOutputStream& KOutputStream::operator<<(unsigned int val)
{
  *this << (size_t)val;
  return *this;
}

void KOutputStream::_move_cursor()
{
  unsigned short position = (_cursor_l * 80) + _cursor_c;

  OUTB(0x3D4, 14);
  OUTB(0x3D5, (position >> 8));
  OUTB(0x3D4, 15);
  OUTB(0x3D5, position);
}

void KOutputStream::_clear_screen()
{
  unsigned int i = 0, j = 0;

  for ( ; j < LINE_NUMBER; j++)
    for (i = 0; i < COLUMN_NUMBER; i++)
    {
      _video_mem[(j * 80 + i) * 2] = 0;
      _video_mem[(j * 80 + i) * 2 + 1] = _attr;
    }
}

void KOutputStream::_display_tab()
{
  unsigned char i = 0;

  for ( ; i < 8; i++)
  {
    _video_mem[(_cursor_l * 80 + _cursor_c) * 2] = ' ';
    _video_mem[(_cursor_l * 80 + _cursor_c) * 2 + 1] = _attr;
    _cursor_c++;
    if (_cursor_c >= 80)
    {
      _cursor_l++;
      _cursor_c = 0;
    }
    if (_cursor_l >= 25)
      _cursor_l = 0;
    _move_cursor();
  }
}

void KOutputStream::_display_char(char c)
{
  if (c == '\n')
  {
    _cursor_l++;
    _cursor_c = 0;
    return;
  }
  else if (c == '\r')
  {
    _cursor_c = 0;
    return;
  }
  else if (c == '\t')
  {
    _display_tab();
    return;
  }
  else
  {
    _video_mem[(_cursor_l * 80 + _cursor_c) * 2] = c;
    _video_mem[(_cursor_l * 80 + _cursor_c) * 2 + 1] = _attr;
  }

  _cursor_c++;
  if (_cursor_c >= 80)
  {
    _cursor_l++;
    _cursor_c = 0;
  }
  if (_cursor_l >= 25)
    _cursor_l = 0;
  _move_cursor();
}

}
