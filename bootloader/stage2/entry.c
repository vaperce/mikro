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

#include "entry.h"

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

  log_display_string("Bootable partition LBA is: ");
  log_display_number(lba_start, 16);

  while (1)
    continue;
}
