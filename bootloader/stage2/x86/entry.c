/*
 * File: entry.c
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: Entry point of the bootloader
 *
 */

#include <types.hh>
#include <multiboot.h>
#include <elf.h>

#include "logger.h"
#include "memory_map.h"
#include "ata_pio_48.h"
#include "mbr.h"
#include "ext2.h"
#include "abort.h"
#include "utils.h"
#include "multiboot_info.h"
#include "elf_loader.h"
#include "allocator.h"

#include "entry.h"

#define KERNEL_NAME "mikro"

static ELF_EHDR* loadKernelOnExt2(u64 lba_start,
                                  struct e820entry* mem_map,
                                  u32 entry_number)
{
  struct Ext2Infos infos;
  struct Ext2Super spb;
  infos.spb = &spb;
  infos.lba = &lba_start;

  ext2GetSuper(&infos);

  char bgd_buff[1024 << spb.s_log_block_size];
  infos.bgd = (struct Ext2BlockGroupEntry*)&bgd_buff;
  ext2GetBlock(&infos);

  char root_ino_buff[1024 << spb.s_log_block_size];
  struct Ext2Inode* root_ino = ext2GetInode(&infos, root_ino_buff,
                                            EXT2_ROOT_INO);

  char kernel_ino_buff[1024 << spb.s_log_block_size];
  struct Ext2Inode* kernel_ino = ext2GetFileFromDir(&infos, root_ino,
                                                    kernel_ino_buff,
                                                    KERNEL_NAME);
  if (kernel_ino == 0)
    abort("Kernel image not found.");

  return elfLoad(&infos, kernel_ino, mem_map, entry_number);
}

void entry(struct e820entry* mem_map, u32 entry_number)
{
  log_init();
  log_display_string("Mikro-bootloader - Stage 2\n\n");

  if (allocator_init(mem_map, entry_number) != 0)
    abort("Could not init the early allocator");

  /* Save the memory map to a safe location */
  struct e820entry* saved_mem_map = malloc(sizeof (struct e820entry) * entry_number);
  memcpy(saved_mem_map, mem_map, sizeof (struct e820entry) * entry_number);
  mem_map = saved_mem_map;

  char* buff = malloc(sizeof (char) * 512);
  enum Drive drv = Master;
  struct BootSector* bsector = (struct BootSector*)buff;
  u32 lba_start = 0;

  readATA(drv, 0, 1, (short*)buff);
  lba_start = findBootable(bsector);

  ELF_EHDR* elf_h = loadKernelOnExt2(lba_start, mem_map, entry_number);

  if (elf_h == 0)
    abort("Kernel loading fail");

  multiboot_info_t info;
  struct multiboot_header* multi_h =
                           findMultibootHeader((char*)elf_h);

  if (multi_h == 0)
    abort("Kernel is not multiboot compliant");
  fillMultibootInfo(multi_h, &info, mem_map, entry_number);

  void* ep = (void*)elf_h->e_entry;

  JUMP_TO_KERNEL(MULTIBOOT_BOOTLOADER_MAGIC, &info, ep);

  /* Should never be reached */
  abort("Fail to jump to the kernel code");
}
