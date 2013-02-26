/*
 * File: display_writer.cc
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: Class that displays objects on screen
 *
 */

#include <x86/io.hh>

#include <x86/display_writer.hh>

/* Global Object */
DisplayWriterX86 dwriter_x86;
DisplayWriterGeneric* dwriter_generic = &dwriter_x86;

DisplayWriterX86::DisplayWriterX86()
  : DisplayWriterGeneric(),
    _video_mem ((char*)0xb8000),
    _cursor_c (0),
    _cursor_l (0),
    _attr (DEFAULT_ATTR)
{
  _moveCursor();
  _clearScreen();
}

void DisplayWriterX86::_moveCursor()
{
  unsigned short position = (_cursor_l * 80) + _cursor_c;

  OUTB(0x3D4, 14);
  OUTB(0x3D5, (position >> 8));
  OUTB(0x3D4, 15);
  OUTB(0x3D5, position);
}

void DisplayWriterX86::_clearScreen()
{
  unsigned int i = 0, j = 0;

  for ( ; j < LINE_NUMBER; j++)
    for (i = 0; i < COLUMN_NUMBER; i++)
    {
      _video_mem[(j * 80 + i) * 2] = 0;
      _video_mem[(j * 80 + i) * 2 + 1] = _attr;
    }
}

void DisplayWriterX86::_displayTab()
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
    _moveCursor();
  }
}

void DisplayWriterX86::writeChar(char c)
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
    _displayTab();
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
  _moveCursor();
}

