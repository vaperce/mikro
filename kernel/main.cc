#include "multiboot.h"

#include "console/console.hh"

extern "C" void k_main(unsigned long magic, multiboot_info_t*	info)
{
  (void) magic;
  (void) info;

  {
    kCsl csl;
    csl.init();

    const char* hello = "Hello World";
    csl.display_string(hello);

    while (1)
      ;
  }

  return;
}
