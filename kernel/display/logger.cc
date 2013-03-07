/*
 * File: logger.cc 
 * Author: Julien Freche <julien.freche@lse.epita.fr> 
 *
 * Description: Handler logs in the kernel side
 *
 */

#include <display_manager.hh>

#include <logger.hh>

namespace log
{

Logger<RealLogger> fatal(Fatal, "FTL", COLOR_RED | COLOR_BG(COLOR_WHITE));
Logger<RealLogger> err(Error, "ERR", COLOR_RED);
Logger<RealLogger> warn(Warning, "WRN", COLOR_YELLOW);
Logger<RealLogger> info(Info, "INF", COLOR_GREEN);
Logger<RealLogger> verbose(Verbose, "VRB", ATTR_DEFAULT);

#ifdef DEBUG

const char* log_focus_module = 0;
const char* log_current_module = 0;

Logger<RealLogger> debug(Debug, "DBG", COLOR_BLUE);
LogLevel global_log_level = Debug;
#else
Logger<FakeLogger> debug(Debug, "DBG");
LogLevel global_log_level = Info;
#endif /* DEBUG */

}
