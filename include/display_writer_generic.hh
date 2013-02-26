/*
 * File: display_writer_generic.hh
 * Author: Julien Freche <julien.freche@lse.epita.fr> 
 *
 * Description: Arch independant class that print char on screen
 *
 */

#ifndef DISPLAY_WRITER_GENERIC_HH_
# define DISPLAY_WRITER_GENERIC_HH_

class DisplayWriterGeneric
{
  public:
    DisplayWriterGeneric();

    virtual void writeChar(char c) = 0;
};

#endif /* !DISPLAY_WRITER_GENERIC_HH_ */
