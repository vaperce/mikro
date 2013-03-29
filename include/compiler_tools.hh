/**
 * \file compiler_tools.hh
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief All built-in compiler tools
 */

#ifndef COMPILER_TOOLS_HH_
#define COMPILER_TOOLS_HH_

#define likely(x) __builtin_expect((x), true)
#define unlikely(x) __builtin_expect((x), false)
#define asmcall __attribute__ ((regparm(0)))

#endif /* !COMPILER_TOOLS_HH_ */
