/*
 * File: ext2.c
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: Minimalist read only ext2 implementation
 *
 */

#include "abort.h"
#include "ata_pio_48.h"

#include "ext2.h"

void ext2GetSuper(struct Ext2Super* buff, u64 lba)
{
  enum Drive d = Master;

  readATA(d, lba + EXT2_SPB_OFFSET, EXT2_SPB_SIZE / 512, (short*)buff);

  if (buff->s_magic != EXT2_SUPER_MAGIC)
    abort("Invalid super block in ext2 partition");
}

struct Ext2BlockGroupEntry* ext2GetBlock(struct Ext2Super* spb, char* buff, u64 lba)
{
  enum Drive d = Master;

  readATA(d, lba + EXT2_BGD_OFFSET, (1024 << spb->s_log_block_size) / 512,
          (short*)buff);

  return (struct Ext2BlockGroupEntry*)buff;
}

