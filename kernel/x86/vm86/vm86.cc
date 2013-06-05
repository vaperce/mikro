/**
 * \file vm86.cc
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief Virtual Mode 86 mangement
 */

#include "arch/asm.hh"
#include "task_manager.hh"
#include "arch/vm86.hh"
#include "paging.hh"
#include "cstring.hh"

extern "C" void gotoVM86();
extern void *taskVM86;
extern void *taskVM86_end;

bool testVM86()
{
  void *copyPtr;
  mem::AddressSpace *ad = mem::newAD();

  if (!ad)
    return false;

  if (ad->mmap((void *) VM86_TASK_EIP, 1, mem::READ | mem::WRITE | mem::EXEC)
      != (void *) VM86_TASK_EIP)
    goto err_handling;

  ad->mmapVM86(); // Map V: 0x0 P: 0x0 which is normally unauthorized

  if (ad->mmap((void *) 0x2000, (void *) 0x2000, 254,
        mem::READ | mem::WRITE | mem::EXEC)
       != (void *) 0x2000)
    goto err_handling;

  copyPtr = mem::kernelAD.mmap((void *) 0x0, *ad, (void *) 0x1000, 1,
      mem::READ | mem::WRITE);

  if (!copyPtr)
    goto err_handling;

  memcpy(copyPtr, &taskVM86, (size_t) &taskVM86_end - (size_t) &taskVM86);

  if (!mem::kernelAD.munmap(copyPtr))
    goto err_handling;

  asmf::regs::set_cr3((size_t) ad->getPDT());
  gotoVM86();

  return true;

err_handling:
  delete ad;
  return false;
}
