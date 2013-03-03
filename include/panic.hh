/*
 * File: panic.hh 
 * Author: Julien Freche <julien.freche@lse.epita.fr> 
 *
 * Description: Print an error message and abort execution
 *
 */

#ifndef PANIC_HH_
# define PANIC_HH_

namespace err
{
  void panic(const char* msg) __attribute__((noreturn));
}

#endif /* !PANIC_HH_ */
