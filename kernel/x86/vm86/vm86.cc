/**
 * \file vm86.cc
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief Virtual Mode 86 mangement
 */

#include "arch/asm.hh"
#include "task_manager.hh"
#include "arch/vm86.hh"
#include "cstring.hh"

extern "C" void gotoVM86();
extern void *taskVM86;
extern void *taskVM86_end;
extern void *taskVM86_opcode;

mem::AddressSpace *VM86::_ad;
Spinlock VM86::_lock;

void VM86::doInt(Regs *regs, u8 intNum)
{
  void *copyPtr;
  char *opcode = (char *) &taskVM86_opcode;

  _lock.lock();
  _ad = mem::newAD();

  /* Map all needed stuffs in a userland AS */
  if (!_ad)
    return;

  if (_ad->mmap((void *) VM86_TASK_EIP, 1, mem::READ | mem::WRITE | mem::EXEC)
      != (void *) VM86_TASK_EIP)
    goto err_handling;

  _ad->mmapVM86(); // Map V: 0x0 P: 0x0 which is normally unauthorized

  if (_ad->mmap((void *) 0x2000, (void *) 0x2000, 254,
        mem::READ | mem::WRITE | mem::EXEC)
       != (void *) 0x2000)
    goto err_handling;

  copyPtr = mem::kernelAD.mmap((void *) 0x0, *_ad, (void *) 0x1000, 1,
      mem::READ | mem::WRITE);

  if (!copyPtr)
    goto err_handling;

  /* Set int opcode */
  opcode[0] = 0xCD;
  opcode[1] = intNum;

  /* Copy binary and stack */
  memcpy(copyPtr, &taskVM86, (size_t) &taskVM86_end - (size_t) &taskVM86);
  memcpy((void *) ((char *) copyPtr + VM86_TASK_ESP_OFF), (void *) regs,
      sizeof(Regs));

  if (!mem::kernelAD.munmap(copyPtr))
    goto err_handling;

  /* Go to VM86 */
  asmf::regs::set_cr3((size_t) _ad->getPDT());
  gotoVM86();

  /* This code is not reachable */

err_handling:
  clear();
}
