/*
 * File: console.hh
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: Class that displays objects on screen
 *
 */

#ifndef CONSOLE_H_
# define CONSOLE_H_

# include <types.hh>

# define DEFAULT_ATTR 0x07
# define BLUE_ATTR 0x17
# define LINE_NUMBER 25
# define COLUMN_NUMBER 80

namespace mko
{
  struct StreamBaseHelper
  {
    StreamBaseHelper(unsigned char b)
      : base (b)
    {
    }

    unsigned char base;
  };

  class KOutputStream
  {
    public:
      KOutputStream();
  
      KOutputStream& operator<<(const char* s);
      KOutputStream& operator<<(char c);
      KOutputStream& operator<<(int num);
      KOutputStream& operator<<(unsigned int num);
      KOutputStream& operator<<(unsigned long num);
      KOutputStream& operator<<(void* ptr);
      KOutputStream& operator<<(StreamBaseHelper& sbh);

    private:
      void _move_cursor();
      void _display_char(char c);
      void _display_tab();
      void _clear_screen();

      char* _video_mem;
      unsigned char _cursor_c;
      unsigned char _cursor_l;
      unsigned char _attr;

      unsigned char _base;
  };

  extern KOutputStream kout;
  extern StreamBaseHelper hex;
  extern StreamBaseHelper dec;
}

#endif /* !CONSOLE_H_ */
