/*
 * File: logger.hh 
 * Author: Julien Freche <julien.freche@lse.epita.fr> 
 *
 * Description: Handle logs in the kernel side
 *
 */

#ifndef LOGGER_HH_
# define LOGGER_HH_

# include <cstring.hh>

# include <display_manager.hh>

namespace log
{
  enum LogLevel
  {
    Fatal = 0,
    Error = 1,
    Warning = 2,
    Info = 3,
    Verbose = 4,
    Debug = 5,
  };

  extern LogLevel global_log_level;

# ifdef DEBUG
  extern const char* log_focus_module;
  extern const char* log_current_module;
# endif

  /* Only used at compile time to enable/disable logs */
  struct RealLogger
  {
  };

  struct FakeLogger
  {
  };

  template<typename U>
  class Logger
  {
    public:
      Logger(enum LogLevel, const char* name);
      Logger<U>& operator()(const char*);
      enum LogLevel lvl;

    private:
      const char* _name;
  };

  template<typename T>
  inline Logger<RealLogger>& operator<<(Logger<RealLogger>& lg, T t);

  template<typename T>
  inline Logger<FakeLogger>& operator<<(Logger<FakeLogger>& lg, T);

  template<>
  class Logger<RealLogger>
  {
    public:
      Logger(enum LogLevel l, const char* name, unsigned char color)
        : lvl (l),
          _name (name),
          _attr (color)
      {
      }

      Logger<RealLogger>& operator()(const char* module)
      {
# ifdef DEBUG
        log_current_module = module;

        if (log_focus_module && log_current_module)
          if (strcmp(log_focus_module, log_current_module))
            return *this;
# endif

        *this << "\n[" 
              << dsp::attr(_attr) << _name << dsp::attr(ATTR_DEFAULT)
              << "] ";

        if (module)
          *this << dsp::attr(COLOR_BLACK | COLOR_LIGHT) 
            << module << dsp::attr(ATTR_DEFAULT) << " : ";

        return *this;
      }

      enum LogLevel lvl;

    private:
      const char* _name;
      unsigned char _attr;
  };

  template<>
  class Logger<FakeLogger>
  {
    public:
      Logger(enum LogLevel, const char*) {};
      inline Logger<FakeLogger>& operator()(const char*)
      {
        return *this;
      }
  };

  extern Logger<RealLogger> fatal;
  extern Logger<RealLogger> err;
  extern Logger<RealLogger> warn;
  extern Logger<RealLogger> info;
  extern Logger<RealLogger> verbose;

# ifdef DEBUG
  extern Logger<RealLogger> debug;
# else
  extern Logger<FakeLogger> debug;
# endif /* DEBUG */

  template<typename T>
  inline Logger<RealLogger>& operator<<(Logger<RealLogger>& lg, T t)
  {
# ifdef DEBUG
    if (log_focus_module && log_current_module)
      if (strcmp(log_focus_module, log_current_module))
        return lg;
# endif

    if (global_log_level < lg.lvl)
      return lg;

    dsp::kout << t;
    return lg;
  }

  template<typename T>
  inline Logger<FakeLogger>& operator<<(Logger<FakeLogger>& lg, T)
  {
    return lg;
  }
}

#endif /* !LOGGER_HH_ */
