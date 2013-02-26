/*
 * File: display_writer.hh 
 * Author: Julien Freche <julien.freche@lse.epita.fr> 
 *
 * Description: Print characters on screen
 *
 */

#ifndef DISPLAY_WRITER_H_
# define DISPLAY_WRITER_H_

# include <display_writer_generic.hh>

# define DEFAULT_ATTR 0x07
# define BLUE_ATTR 0x17
# define LINE_NUMBER 25
# define COLUMN_NUMBER 80

class DisplayWriterX86 : public DisplayWriterGeneric
{
  public:
    DisplayWriterX86();

    virtual void writeChar(char c);

  private:
    void _moveCursor();
    void _displayTab();
    void _clearScreen();

    char* _video_mem;
    unsigned char _cursor_c;
    unsigned char _cursor_l;
    unsigned char _attr;
};

#endif /* !DISPLAY_WRITER_H_ */
