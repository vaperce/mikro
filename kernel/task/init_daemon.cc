/**
 * \file int_daemon.cc
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief Handle init daemons
 */

#include "cstring.hh"
#include "init_daemon.hh"

namespace task
{

List<InitDaemon> initDaemons;

bool InitDaemon::checkElfValid(ElfN_Ehdr* t)
{
  return (strncmp((char*)t->e_ident, ELFMAG, SELFMAG) == 0);
}

u16 InitDaemon::loadRights(ElfN_Phdr* ph)
{
  u16 flags = 0;

  if (ph->p_flags & PF_X)
    flags |= mem::EXEC;
  if (ph->p_flags & PF_R)
    flags |= mem::READ;
  if (ph->p_flags & PF_W)
    flags |= mem::WRITE;

  return flags;
}

int InitDaemon::loadProgramHeader(void* elf, ElfN_Phdr* ph,
    mem::AddressSpace* as)
{
  log::debug("Loader") << "Load program header to vaddr: " << dsp::hex
                       << ph->p_vaddr << " with size: " << ph->p_memsz
                       << dsp::dec;

  u16 rights = loadRights(ph);
  void* addr = as->mmap((void*)ph->p_vaddr,
                        mem::tools::length2nrPages(ph->p_memsz),
                        rights);

  if ((ElfN_Addr)addr != ph->p_vaddr)
  {
    as->munmap(addr);
    return -1;
  }

  void* kaddr = mem::kernelAD.mmap(0, *as, addr,
                                   mem::tools::length2nrPages(ph->p_memsz),
                                   mem::READ | mem::WRITE);
  memcpy(kaddr, (char*)elf + ph->p_offset, ph->p_filesz);
  memset((char*)kaddr + ph->p_filesz, 0, ph->p_memsz - ph->p_filesz);
  mem::kernelAD.munmap(kaddr);

  return 0;
}

void* InitDaemon::load(mem::AddressSpace* as)
{
  ElfN_Ehdr* header = reinterpret_cast<ElfN_Ehdr*>(_vaddr);

  if (!checkElfValid(header))
  {
    log::err("Loader") << "Not a valid ELF file";
    return 0;
  }

  u16 entries = header->e_phnum;

  for (u16 i = 0; i < entries; i++)
  {
    ElfN_Phdr* ph = (ElfN_Phdr*)((char*) _vaddr + header->e_phoff
        + i * header->e_phentsize);

    if (ph->p_type & PT_LOAD)
    {
      if (loadProgramHeader(_vaddr, ph, as) != 0)
        return 0;
    }
  }

  log::debug("Loader") << "Sucessfull load, entry point is: " << dsp::hex
                       << header->e_entry << dsp::dec;
  assert(header->e_entry < (size_t) _vaddr + (_nrPages<< 12));
  return (void*)(header->e_entry);
}

}
