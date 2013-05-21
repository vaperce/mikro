#include <arch/task_manager_i.hh>

extern "C" void schedule();

extern "C" void pit_handle(struct irq::RegsDump *regs)
{
  (void)regs;
  schedule();
}

namespace task
{

  /*
   * 1 - Set tss
   * 2 - Set user code
   * 3 - Set user data
   */

  void TaskManagerImpl<i386>::init()
  {
    mem::MemoryManager *memx;

    log::info("Task") << "init";
    memx = &mem::manager;

    /* 1 */
    memset(&_tss, 0x0, sizeof (tss));
    _tss.ss0 = KERNEL_DATA_SEL;
    memx->arch.gdtm.setGate(TSS, (u32)&_tss, sizeof (tss),
                            GDT_DPL_0 | 0x9,
                            GDT_GRANULARITY_BYTE);
    asmf::ltrw(TSS << 3);

    /* 2 */
    memx->arch.gdtm.setGate(USER_CODE, 0x0, 0xFFFFFFFF,
                            GDT_TYPE_CODE | GDT_DPL_3 | GDT_NOT_SYSTEM,
                            GDT_GRANULARITY_PAGE);

    /* 3 */
    memx->arch.gdtm.setGate(USER_DATA, 0x0, 0xFFFFFFFF,
                            GDT_TYPE_DATA_WRITE | GDT_DPL_3 | GDT_NOT_SYSTEM,
                            GDT_GRANULARITY_PAGE);

    irq::manager.setHandler(PIT_IRQ, &pit_handle);
  }

  /* 1 - Save curent task
   * 2 - Set kernel stack in tss
   * 3 - Set environement in stack
   * 4 - Set CR3
   */

  void TaskManagerImpl<i386>::switchTo(Task *task_from, Task *task_to)
  {
    irq::RegsDumpI386 *cur_regs =
      (irq::RegsDumpI386 *) irq::manager.getCurrentRegsDump();

    /* 1 */
    memcpy(&task_from->arch.regs, cur_regs, sizeof (irq::RegsDumpI386));

    /* 2 */
    _tss.esp0 = task_to->arch.esp0;

    /* 3 */
    memcpy(cur_regs, &task_to->arch.regs, sizeof (irq::RegsDumpI386));

    /* 4 */
    asmf::regs::set_cr3((size_t) task_to->getAS()->getPDT());
  }

  void TaskManagerImpl<i386>::switchToUser(Task *task)
  {
    _tss.esp0 = task->arch.esp0;
    asmf::regs::set_cr3((size_t) task->getAS()->getPDT());

    __asm__ (
        "pushl 0x48(%%eax)      \n"
        "pushl 0x44(%%eax)      \n"
        "pushl 0x40(%%eax)      \n"
        "pushl 0x3C(%%eax)      \n"
        "pushl 0x38(%%eax)      \n"
        "movl 0x10(%%eax), %%gs \n"
        "movl 0xC(%%eax), %%fs  \n"
        "movl 0x4(%%eax), %%es  \n"
        "movl (%%eax), %%ds     \n"
        "movl $0x0, %%ecx       \n"
        "movl $0x0, %%edx       \n"
        "movl $0x0, %%ebx       \n"
        "movl $0x0, %%esp       \n"
        "movl $0x0, %%ebp       \n"
        "movl $0x0, %%esi       \n"
        "movl $0x0, %%edi       \n"
        "movl $0x0, %%eax       \n"
        "iret                   \n"
        :
        : "a" (&task->arch.regs)
        );
  }

  __noreturn void TaskManagerImpl<i386>::idle()
  {
    asmf::irq::sti();
    while (1)
      asmf::hlt();
  }
}
