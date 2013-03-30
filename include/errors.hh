/**
 * \file errors.hh
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief All error handling
 */

#ifndef ERRORS_HH_
#define ERRORS_HH_

#include "compiler_tools.hh"
#include "display_manager.hh"

#define assert(x) \
  do { \
    if (unlikely(x)) { \
      log::fatal << "Assertion failed in " << __FUNCTION__  << " at " << \
          __FILE__ << ":" << __LINE__; \
      panic(); \
    } \
  } while(0)

void panic() __attribute__((noreturn));

#endif /* !ERRORS_HH_ */
