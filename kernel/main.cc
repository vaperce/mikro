#include "multiboot.h"

#include "console/console.hh"

kCsl csl;

extern "C" void k_main(unsigned long magic, multiboot_info_t*	info)
{
  (void) info;
  
  csl.init();
  if (magic != 0x2BADB002)
  {
    /* Something went wrong during boot, abort */
    const char* bootError = "Fatal error during boot, abort ...";
    csl.display_string(bootError);
    return; 
  }

  {

    const char* hello = "Hello World";
    csl.display_string(hello);

    while (1)
      ;
  }

  return;
}
