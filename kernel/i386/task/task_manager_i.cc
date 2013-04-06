#include <arch/task_manager_i.hh>

namespace task
{
  TaskManagerI386 manager_i386;
  TaskManager *manager = &manager_i386;

  TaskManagerI386::TaskManagerI386() : TaskManager()
  {
  }

  /*
   * 1 - Set tss
   * 2 - Set user code
   * 3 - Set user data
   */

  void TaskManagerI386::init()
  {
    uint16_t tss_id = 3;
    uint16_t usercode_id = 4;
    uint16_t userdata_id = 5;
    mem::MemoryManager *memx;

    log::info("Task") << "init";
    memx = &mem::manager;

    /* 1 */
    memset(&_tss, 0x0, sizeof (tss));
    memx->arch.gdtm.setGate(tss_id,  // Too bad, gdt must return ID?
                        (u32)&_tss,
                        sizeof (tss),
                        GDT_DPL_3 | 0x9,
                        GDT_GRANULARITY_BYTE);
    asmf::ltrw(tss_id << 3);

    /* 2 */
    memx->arch.gdtm.setGate(usercode_id,
                        0x0,
                        0xFFFFFFFF,
                        GDT_TYPE_CODE | GDT_DPL_3 | GDT_NOT_SYSTEM,
                        GDT_GRANULARITY_PAGE);

    /* 3 */
    memx->arch.gdtm.setGate(userdata_id,
                        0x0,
                        0xFFFFFFFF,
                        GDT_TYPE_DATA_WRITE | GDT_DPL_3 | GDT_NOT_SYSTEM,
                        GDT_GRANULARITY_PAGE);

  }

  /* 1 - Save curent task
   * 2 - Set kernel stack in tss
   * 3 - Set environement in stack
   * 4 - Acknolegde interrutpion
   * 5 - Set CR3
   */

  void TaskManagerI386::switchTo(Task *task_from, Task *task_to)
  {
    TaskI386 *task_to_i = static_cast<TaskI386*>(task_to);
    TaskI386 *task_from_i = static_cast<TaskI386*>(task_from);
    irq::IRQManager *irq_m;
    irq::RegsDumpI386 *cur_regs;

    cur_regs = static_cast<irq::RegsDumpI386*>(irq::manager.getCurrentRegsDump());

    /* 1 */
    if (task_from_i != 0)
      memcpy(&task_from_i->regs, cur_regs, sizeof (irq::RegsDumpI386));

    /* 2 */
    _tss.esp0 = task_to_i->esp0;

    /* 3 */
    memcpy(cur_regs, &task_to_i->regs, sizeof (irq::RegsDumpI386));

    /* 4 */
    irq_m = &irq::manager;
    irq_m->arch.pic_manager.acknolegde(cur_regs->int_num - PIC_MASTER_INTR);


    /* 5 */
    asmf::regs::set_cr3(task_to_i->cr3);

  }

  /*
   * 1 - Set selector
   * 2 - Get new as
   * 3 - Set interrupt stack
   * 4 - Set stack and entry point
   * 5 - Get cr3
   */

  Task* TaskManagerI386::build(uint32_t entry, u8 dpl)
  {
    TaskI386 *task = new TaskI386();


    /* 1 */

    if (!dpl)
    {
      task->regs.cs = SEG_SELECTOR(1, 0, 0);
      task->regs.ds = SEG_SELECTOR(2, 0, 0);
    }
    else
    {
      task->regs.cs = SEG_SELECTOR(4, 0, 3);
      task->regs.ds = SEG_SELECTOR(5, 0, 3);
    }

    task->regs.ss = task->regs.ds;
    task->regs.es = task->regs.ds;
    task->regs.gs = task->regs.ds;
    task->regs.fs = task->regs.ds;
  
    task->regs.eflags = (1 << 1) | (1 << 9);

    /* 2 */

    task->as = mem::Paging::newAD();

    /* 3 */

    task->esp0 = reinterpret_cast<u32>(mem::kernelAD.mmap(0, 2, mem::READ | mem::WRITE));
    task->esp0 += 4096 * 2 - 100;

    /* 4 */

    task->regs.esp_prev = reinterpret_cast<u32>(task->as->mmap(0, 2, mem::READ | mem::WRITE));
    task->regs.esp_prev += 4096 * 2 - 100;
    task->regs.eip = entry;

    /* 5 */
    task->cr3 = reinterpret_cast<u32>(task->as->getPDT());

    return task;
  }
}
