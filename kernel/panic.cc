/*
 * File: panic.cc
 * Author: Julien Freche <julien.freche@lse.epita.fr> 
 *
 * Description: Print an error message and abort execution
 *
 */

#include <display_manager.hh>

#include <panic.hh>

namespace err
{

void panic(const char* msg)
{
  dsp::kout << "Kernel Panic: " << msg;

  while (1)
    continue;
}

}
