#!/usr/bin/env python

with open("irq_asm_handler.def", "w") as f:
  i = 0
  while i < 256:
    # Instructions that push an error code
    if i in [8, 10, 11, 12, 13, 14, 17]:
      f.write("IRQ_ASM_HANDLER(asm_handler_" + str(i) + ", " +str(i)+   ", nop)\n")
    else:
      f.write("IRQ_ASM_HANDLER(asm_handler_" + str(i) + ", " +str(i)+   ", push $0)\n")
    i+= 1
