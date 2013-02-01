#ifndef CONSOLE_H_
# define CONSOLE_H_

# include "../io.hh"

# define DEFAULT_ATTR 0x07
# define BLUE_ATTR 0x17
# define LINE_NUMBER 25
# define COLUMN_NUMBER 80

class kCsl
{
  public:
    /* Initialize the console manager */
    void init();

    /* Clear the screen */
    void clear_screen();

    /* Change console attributes, background and foreground color */
    void set_attr(unsigned char attr);

    /* Display a character */
    void display_char(char c);

    /* Display a string on screen */
    void display_string(const char* s);

  private:
    void _move_cursor();
    void _display_tab();

    unsigned char _cursor_c;
    unsigned char _cursor_l;
    unsigned char _attr;

    char* _video_mem;
};

#endif /* !CONSOLE_H_ */
