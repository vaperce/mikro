/*
 * File: entry.c
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: Entry point of the bootloader
 *
 */

#include "logger.h"

#include "entry.h"

void entry(void)
{
  log_init();
  log_display_string("Stage 2 - OK\n");

  while (1)
    continue;
}
