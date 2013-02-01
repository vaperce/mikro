#include "console.hh"

void kCsl::_move_cursor()
{
  unsigned short position = (_cursor_l * 80) + _cursor_c;

  OUTB(0x3D4, 14);
  OUTB(0x3D5, (position >> 8));
  OUTB(0x3D4, 15);
  OUTB(0x3D5, position);
}

void kCsl::clear_screen()
{
  unsigned int i = 0, j = 0;

  for ( ; j < LINE_NUMBER; j++)
    for (i = 0; i < COLUMN_NUMBER; i++)
    {
      _video_mem[(j * 80 + i) * 2] = 0;
      _video_mem[(j * 80 + i) * 2 + 1] = _attr;
    }
}

void kCsl::init()
{
  _video_mem = (char*) 0xb8000;
  _cursor_c = 0;
  _cursor_l = 0;
  _move_cursor();
  _attr = DEFAULT_ATTR;
  clear_screen ();
}

void kCsl::set_attr(unsigned char attr)
{
  _attr = attr;
}

void kCsl::_display_tab()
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

void kCsl::display_char(char c)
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

void kCsl::display_string(const char* s)
{
  unsigned int i = 0;
  for ( ; s[i]; i++)
    display_char(s[i]);
}

