/**
 * \file errors.hh
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief All error handling
 */

#ifndef ERRORS_HH_
#define ERRORS_HH_

#define assert(x) \
  do { \
    if (unlikely(x)) \
      panic("Assertion failed in %s at %s:%i", __FUNCTION__, __FILE__, \
          __LINE__); \
  } while(0)

template <typename... Args>
void panic(const char *s, Args... args) __attribute__((noreturn));

#endif /* !ERRORS_HH_ */
