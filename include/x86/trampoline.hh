/*
 * File: trampoline.hh 
 * Author: Julien Freche <julien.freche@lse.epita.fr> 
 *
 * Description: Macros for the trampoline code that will boot APs
 *
 */

#ifndef TRAMPOLINE_HH_
# define TRAMPOLINE_HH_

# define TR_START_AP_VECTOR 0x42
# define TR_START_AD_ADDR (TR_START_AP_VECTOR << 12)
# define TR_START_AP_SIZE 0x1000

#endif /* !TRAMPOLINE_HH_ */
