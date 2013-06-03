/**
 * \file errors.hh
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief All error handling
 */

#ifndef ERRORS_HH_
#define ERRORS_HH_

#include "compiler_tools.hh"
#include "logger.hh"

#define assert(x) \
  do { \
    if (unlikely(!(x))) { \
      log::fatal("PANIC") << "Assertion failed in " << __FUNCTION__  << \
      " at " << __FILE__ << ":" << __LINE__; \
      panic(); \
    } \
  } while(0)

#define assertFalse(x) \
  do { \
    if (unlikely(x)) { \
      log::fatal("PANIC") << "Assertion failed in " << __FUNCTION__  << \
      " at " << __FILE__ << ":" << __LINE__; \
      panic(); \
    } \
  } while(0)

__noreturn void panic();
__noreturn void earlyAbort(const char* err);

#endif /* !ERRORS_HH_ */
