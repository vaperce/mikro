#include <cpu.hh>
#include <scheduler_dummy.hh>

namespace scheduler
{
  SchedulerImpl<Dummy>::SchedulerImpl()
  {
  }

  bool SchedulerImpl<Dummy>::addThread(task::Thread *thread)
  {
    _slthreads.lock();
    if (thread->getStatus(task::RUNNING))
    {
      _slthreads.unlock();
      return false;
    }
    thread->setStatus(task::RUNNING);

    if (!thread->unsetAndCheckStatus(task::UNSCHEDULE_ME))
      _threads.push_back(thread);
    _slthreads.unlock();

    return true;
  }

  bool SchedulerImpl<Dummy>::removeThread(task::Thread *thread)
  {
    _slthreads.lock();
    if (!thread->getStatus(task::RUNNING))
    {
      _slthreads.unlock();
      return false;
    }

    thread->unsetStatus(task::RUNNING);

    for (u32 i = 0; i < cpu::number; i++)
      if (cpu::cpus[i]->current_thread == thread)
      {
        thread->setStatus(task::UNSCHEDULE_ME);

        _slthreads.unlock();
        return true;
      }

    _threads.erase(thread);
    _slthreads.unlock();

    return true;
  }

  void SchedulerImpl<Dummy>::initSchedule()
  {
    _slthreads.lock();

    if (_threads.empty())
    {
      cpu::myself->current_thread = 0;
      _slthreads.unlock();

      task::manager.idle();
    }

    task::Thread* thread_to = _threads.pop_front();
    cpu::myself->current_thread = thread_to;

    _slthreads.unlock();

    thread_to->gotoUser();
  }

  void SchedulerImpl<Dummy>::directSchedule(irq::RegsDump *curDump,
      task::Thread *thread)
  {
    task::Thread* thread_from = cpu::myself->current_thread;
    task::Thread* thread_to = thread;

    _slthreads.lock();

    if (thread_from)
      _threads.push_back(thread_from);
    cpu::myself->current_thread = thread_to;

    _slthreads.unlock();

    // FIXME: probable synchronisation issue here -- save must be placed before
    //        added back to the list
    if (thread_from)
      thread_from->save(curDump);
    thread_to->restore(curDump);
  }

  void SchedulerImpl<Dummy>::schedule(irq::RegsDump *curDump)
  {
    task::Thread* thread_from = cpu::myself->current_thread;
    task::Thread* thread_to;

    _slthreads.lock();
    if (_threads.empty())
    {
      /* Idle case */
      if (thread_from && thread_from->unsetAndCheckStatus(task::UNSCHEDULE_ME))
      {
        cpu::myself->current_thread = 0;
        _slthreads.unlock();

        thread_from->save(curDump);
        task::manager.idle();
      }

      _slthreads.unlock();
      return;
    }

    if (thread_from && !thread_from->unsetAndCheckStatus(task::UNSCHEDULE_ME))
      _threads.push_back(thread_from);

    thread_to = _threads.pop_front();
    cpu::myself->current_thread = thread_to;
    _slthreads.unlock();

    // FIXME: probable synchronisation issue here -- save must be placed before
    //        added back to the list
    if (thread_from)
      thread_from->save(curDump);
    thread_to->restore(curDump);
  }
}
