#include "logger.h"

#include "entry.h"

void entry(void)
{
  csl_init();
  csl_clear_screen();
  csl_display_string("Stage 2 - OK");

  while (1)
    continue;
}
