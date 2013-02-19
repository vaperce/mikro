/*
 * File: entry.h
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: Entry point of the bootloader
 *
 */

#ifndef ENTRY_H_
# define ENTRY_H_

void entry(struct e820entry* mem_map, u32 entry_number)
          __attribute__((section(".entry")));

#endif /* !ENTRY_H_ */
