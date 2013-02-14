/*
 * File: io.h
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: Some useful macros for IO
 *
 */

#ifndef IO_H
# define IO_H

# define OUTB(Port, Value)			\
  asm volatile ("outb %0, %1" : : "a" ((char)(Value)), "dN" ((short)(Port)))

# define INB(Port, Value)			\
  asm volatile ("inb %1, %0" : "=a" (Value) : "dN" ((short)(Port)))

#endif /* !IO_H */
