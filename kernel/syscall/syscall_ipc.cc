/**
 * \file syscall_ipc.cc
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief System calls for inter process communication
 */

#include "cpu.hh"
#include "paging.hh"
#include "scheduler.hh"
#include "syscall.hh"

int sys_channel_create(const char* name, u32 flags)
{
  (void) name;
  (void) flags;
  return 0;
}

int sys_channel_close(int ch)
{
  (void) ch;
  return 0;
}

int sys_channel_open(const char* name, u32 flags)
{
  (void) name;
  (void) flags;
  return 0;
}

int sys_channel_send(int ch, const void* mess, size_t size, u32 flags)
{
  (void) ch;
  (void) mess;
  (void) size;
  (void) flags;
  return 0;
}

int sys_channel_recv(int ch, void** mess, size_t* size, u32 flags)
{
  (void) ch;
  (void) mess;
  (void) size;
  (void) flags;
  return 0;
}

int sys_channel_srecv(int ch, void* mess, size_t* size, u32 flags)
{
  (void) ch;
  (void) mess;
  (void) size;
  (void) flags;
  return 0;
}

int sys_channel_listen(int ch, void** mess, size_t* size, mhandle* mh,
    u32 flags)
{
  (void) ch;
  (void) mess;
  (void) size;
  (void) mh;
  (void) flags;
  return 0;
}

int sys_channel_reply_close(mhandle* mh, const void* mess, size_t size)
{
  (void) mh;
  (void) mess;
  (void) size;
  return 0;
}

int sys_channel_send_event(int ch, pid_t pid, const void* mess, size_t size)
{
  (void) ch;
  (void) pid;
  (void) mess;
  (void) size;
  return 0;
}

int sys_channel_change_private(mhandle* mh, size_t dprivate)
{
  (void) mh;
  (void) dprivate;
  return 0;
}
