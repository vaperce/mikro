#include <arch/task_manager_i.hh>
#include <cpu.hh>

extern "C" void schedule(struct irq::RegsDump *regs);

extern "C" void pit_handle(struct irq::RegsDump *regs)
{
  schedule(regs);
}

namespace task
{

void TaskManagerImpl<i386>::init()
{
  _tss = new tss[cpu::number];
  assert(!_tss);

  tss *curTss = _tss;
  for (u32 i = 0; i < cpu::number; i++)
    memset(curTss++, 0x0, sizeof (tss));

  initAp();
}

void TaskManagerImpl<i386>::initAp()
{
  mem::MemoryManager *memx;
  memx = &mem::manager;

  /* Set tss */
  tss *cpuTss = &_tss[cpu::myself->id];

  cpuTss->ss0 = KERNEL_DATA_SEL;
  cpuTss->esp0 = (u32) mem::kernelAD.mmap(0, 2, mem::READ | mem::WRITE);
  assert(!cpuTss->esp0);
  cpuTss->esp0 += 4096 * 2;

  memx->arch.gdtm.setGate(TSS, (u32)cpuTss, sizeof (tss),
                          GDT_DPL_0 | 0x9,
                          GDT_GRANULARITY_BYTE);
  asmf::ltrw(TSS << 3);

  /* Set user code */
  memx->arch.gdtm.setGate(USER_CODE, 0x0, 0xFFFFFFFF,
                          GDT_TYPE_CODE | GDT_DPL_3 | GDT_NOT_SYSTEM,
                          GDT_GRANULARITY_PAGE);

  /* Set user data */
  memx->arch.gdtm.setGate(USER_DATA, 0x0, 0xFFFFFFFF,
                          GDT_TYPE_DATA_WRITE | GDT_DPL_3 | GDT_NOT_SYSTEM,
                          GDT_GRANULARITY_PAGE);

  irq::manager.setHandler(PIT_IRQ, &pit_handle);
  log::info("Task") << "init";
}

__noreturn void TaskManagerImpl<i386>::idle()
{
  asmf::irq::sti();
  while (1)
    asmf::hlt();
}

}
