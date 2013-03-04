/*
 * File: display_manager.hh 
 * Author: Julien Freche <julien.freche@lse.epita.fr> 
 *
 * Description: Class that defines stream operators to write on screen
 *
 */

#ifndef DISPLAY_HH_
# define DISPLAY_HH_

# include <types.hh>
# include <display_writer.hh>

namespace dsp
{
  struct StreamBaseHelper
  {
    StreamBaseHelper(unsigned char b)
      : base (b)
    {
    }

    unsigned char base;
  };

  class DisplayManager
  {
    public:
      DisplayManager();

      DisplayManager& operator<<(const char* s);
      DisplayManager& operator<<(char c);
      DisplayManager& operator<<(int num);
      DisplayManager& operator<<(unsigned int num);
      DisplayManager& operator<<(unsigned long num);
      DisplayManager& operator<<(void* ptr);
      DisplayManager& operator<<(StreamBaseHelper& sbh);

    private:
      unsigned char _base;
  };

  /* Used by all objects to print info on screen */
  extern DisplayWriter* dwriter;
  extern DisplayManager kout;
  extern StreamBaseHelper hex;
  extern StreamBaseHelper dec;
  extern StreamBaseHelper bin;
}

#endif /* !DISPLAY_HH_ */
