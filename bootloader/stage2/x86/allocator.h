/*
 * File: allocator.h
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: Dummy allocator for the bootloader
 *
 */

#ifndef ALLOCATOR_H_
# define ALLOCATOR_H_

# include "memory_map.h"

int allocator_init(struct e820entry* mem_map, u32 entry_number);

void* malloc(size_t sz);
void* malloc_page_aligned(size_t sz);
void* get_mem_limit();

#endif /* !ALLOCATOR_H_ */
