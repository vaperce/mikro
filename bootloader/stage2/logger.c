#include "io.h"

#include "logger.h"

static char* csl_video_mem;

static unsigned char csl_cursor_c;
static unsigned char csl_cursor_l;

static unsigned char csl_attr;

static void csl_move_cursor()
{
  unsigned short position = (csl_cursor_l * 80) + csl_cursor_c;

  OUTB(0x3D4, 14);
  OUTB(0x3D5, (position >> 8));
  OUTB(0x3D4, 15);
  OUTB(0x3D5, position);
}

static void csl_display_tab()
{
  unsigned char i = 0;

  for ( ; i < 8; i++)
  {
    csl_video_mem[(csl_cursor_l * 80 + csl_cursor_c) * 2] = ' ';
    csl_video_mem[(csl_cursor_l * 80 + csl_cursor_c) * 2 + 1] = csl_attr;
    csl_cursor_c++;
    if (csl_cursor_c >= 80)
    {
      csl_cursor_l++;
      csl_cursor_c = 0;
    }
    if (csl_cursor_l >= 25)
      csl_cursor_l = 0;
    csl_move_cursor();
  }
}

void csl_clear_screen()
{
  unsigned int i = 0, j = 0;

  for ( ; j < LINE_NUMBER; j++)
    for (i = 0; i < COLUMN_NUMBER; i++)
    {
      csl_video_mem[(j * 80 + i) * 2] = 0;
      csl_video_mem[(j * 80 + i) * 2 + 1] = csl_attr;
    }
}

void csl_init()
{
  csl_video_mem = (char*)VGA_MEM;
  csl_cursor_c = 0;
  csl_cursor_l = 0;
  csl_move_cursor();
  csl_attr = DEFAULT_ATTR;
  csl_clear_screen ();
}

void csl_set_attr(unsigned char attr)
{
  csl_attr = attr;
}

void csl_display_char(char c)
{
  if (c == '\n')
  {
    csl_cursor_l++;
    csl_cursor_c = 0;
    return;
  }
  else if (c == '\r')
  {
    csl_cursor_c = 0;
    return;
  }
  else if (c == '\t')
  {
    csl_display_tab();
    return;
  }
  else
  {
    csl_video_mem[(csl_cursor_l * 80 + csl_cursor_c) * 2] = c;
    csl_video_mem[(csl_cursor_l * 80 + csl_cursor_c) * 2 + 1] = csl_attr;
  }

  csl_cursor_c++;
  if (csl_cursor_c >= 80)
  {
    csl_cursor_l++;
    csl_cursor_c = 0;
  }
  if (csl_cursor_l >= 25)
    csl_cursor_l = 0;
  csl_move_cursor();
}

void csl_display_string(char* s)
{
  unsigned int i = 0;
  for ( ; s[i]; i++)
    csl_display_char(s[i]);
}

