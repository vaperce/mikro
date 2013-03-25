/*
 * File: init.hh 
 * Author: Julien Freche <julien.freche@lse.epita.fr> 
 *
 * Description: Init functions
 *
 */

#ifndef INIT_H_
# define INIT_H_

#include <multiboot.h>

int init(multiboot_info_t* info);

#endif /* !INIT_H_ */
