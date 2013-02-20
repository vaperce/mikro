/*
 * File: entry.c
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: Entry point of the bootloader
 *
 */

#include "logger.h"
#include "memory_map.h"
#include "types.h"
#include "ata_pio_48.h"
#include "mbr.h"
#include "ext2.h"
#include "abort.h"

#include "entry.h"

#define KERNEL_NAME "mikro"
#define KERNEL_LOAD_ADDR 0x100000

int loadKernelOnExt2(u64 lba_start)
{
  struct Ext2Super spb;

  ext2GetSuper(&spb, lba_start);

  char bgd_buff[1024 << spb.s_log_block_size];
  struct Ext2BlockGroupEntry* bgd = ext2GetBlock(&spb, bgd_buff, lba_start);

  char root_ino_buff[1024 << spb.s_log_block_size];
  struct Ext2Inode* root_ino = ext2GetInode(&spb, bgd, root_ino_buff,
                                            lba_start, EXT2_ROOT_INO);

  char kernel_ino_buff[1024 << spb.s_log_block_size];
  struct Ext2Inode* kernel_ino = ext2GetFileFromDir(&spb, bgd, root_ino,
                                                    kernel_ino_buff, lba_start,
                                                    KERNEL_NAME);
  if (kernel_ino == 0)
    abort("Kernel image not found.");

  ext2ReadFileContent(&spb, kernel_ino, (char*)KERNEL_LOAD_ADDR, lba_start);

  return 0;
}

void entry(struct e820entry* mem_map, u32 entry_number)
{
  log_init();
  log_display_string("Stage 2 - OK\n\n");
  log_display_string("Memory map (unsorted) : \n");

  for (unsigned int i = 0; i < entry_number; i++)
  {
    log_display_number(mem_map[i].addr, 16);
    log_display_string(" -- ");
    log_display_number(mem_map[i].size, 16);
    log_display_string(" -- ");
    if (mem_map[i].type == E820_FREE)
      log_display_string("Free");
    else
      log_display_string("Not usable");
    log_display_string("\n");
  }

  char buff[512];
  enum Drive drv = Master;

  readATA(drv, 0, 1, (short*)buff);

  struct BootSector* bsector = (struct BootSector*)buff;
  u32 lba_start = 0;

  lba_start = findBootable(bsector);

  if (loadKernelOnExt2(lba_start) != 0)
    abort("Kernel loading fail");

  while (1)
    continue;
}
