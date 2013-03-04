#ifndef SERIAL_MANAGER_HH_
# define SERIAL_MANAGER_HH_

# include <display_writer.hh>

namespace serial
{
  enum e_type
  {
    COM_1,
    COM_2,
    COM_3,
    COM_4
  };

  class SerialManager : public dsp::DisplayWriter
  {
  };

  extern SerialManager* manager;
}

#endif /* SERIAL_MANAGER_HH_ */
