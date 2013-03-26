#include <i386/task_manager_i.hh>

namespace task
{
  TaskManagerI386 manager_i386;
  TaskManager *manager = &manager_i386;

  TaskManagerI386::TaskManagerI386() : TaskManager()
  {
  }

  /*
   * 1 - Set tss
   */

  void TaskManagerI386::init()
  {
    uint16_t tss_id = 3;
    mem::MemoryManagerX86 *memx;

    log::info("Task") << "init";
    memx = static_cast<mem::MemoryManagerX86*>(mem::manager);

    /* 1 */
    memset(&_tss, 0x0, sizeof (tss));
    memx->_gdtm.setGate(tss_id,  // Too bad, gdt must return ID?
                        (u32)&_tss,
                        sizeof (tss),
                        GDT_DPL_3 | 0x9,
                        0);
    AsmX86::ltrw(tss_id << 3);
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
    irq::IRQManagerI386 *irq_m;
    irq::RegsDumpI386   *cur_regs;

    cur_regs = static_cast<irq::RegsDumpI386*>(irq::manager->getCurrentRegsDump());
      
    /* 1 */  
    if (task_from_i != 0)
      memcpy(&task_from_i->regs, cur_regs, sizeof (irq::RegsDumpI386));

    /* 2 */
    _tss.esp0 = task_to_i->esp0;

    /* 3 */
    memcpy(cur_regs, &task_to_i->regs, sizeof (irq::RegsDumpI386));

    /* 4 */
    irq_m = static_cast<irq::IRQManagerI386*>(irq::manager);
    irq_m->pic_manager.acknolegde(cur_regs->int_num - PIC_MASTER_INTR);


    /* 5 */
    AsmI386::set_cr3(task_to_i->cr3);

  }

  Task* TaskManagerI386::build(uint32_t entry, u8 dlp)
  {
    TaskI386 *task = new TaskI386();

    task->regs.eip = entry;

    /* FIXME: when alloc is donne
     * do:
     */

    (void)dlp;
    __asm__ __volatile__ ("mov %%esp, %0" : "=&r" (task->regs.esp));
    task->esp0 = task->regs.esp;
    
    task->regs.cs = 0x8;
    task->regs.ds = 0x10;
    task->regs.ss = 0x10;
    task->regs.es = 0x10;
    task->regs.gs = 0x10;
    task->regs.fs = 0x10;

    task->cr3 = AsmI386::get_cr3();
    /* done */

    return task;
  }
}
