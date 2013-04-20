/*
 * File: loader.cc
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: Minimal binary loader for the kernel
 *
 */

#include <cstring.hh>

#include <loader.hh>

#ifdef MIKRO64
# define ElfN_Ehdr Elf64_Ehdr
# define ElfN_Phdr Elf64_Phdr
# define ElfN_Addr Elf64_Addr
#else
# define ElfN_Ehdr Elf32_Ehdr
# define ElfN_Phdr Elf32_Phdr
# define ElfN_Addr Elf32_Addr
#endif /*! MIKRO64 */

namespace load
{

static bool checkElfValid(ElfN_Ehdr* t)
{
  return (strncmp((char*)t->e_ident, ELFMAG, SELFMAG) == 0);
}

static u16 loadRights(ElfN_Phdr* ph)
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

static int loadProgramHeader(void* elf, ElfN_Phdr* ph, mem::AddressSpace* as)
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

void* loadElfFromMem(void* elf, mem::AddressSpace* as)
{
  ElfN_Ehdr* header = reinterpret_cast<ElfN_Ehdr*>(elf);

  if (!checkElfValid(header))
  {
    log::err("Loader") << "Not a valid ELF file";
    return 0;
  }

  u16 entries = header->e_phnum;

  for (u16 i = 0; i < entries; i++)
  {
    ElfN_Phdr* ph = (ElfN_Phdr*)((char*)elf + header->e_phoff
                                            + i * header->e_phentsize);

    if (ph->p_type & PT_LOAD)
    {
      if (loadProgramHeader(elf, ph, as) != 0)
        return 0;
    }
  }

  log::debug("Loader") << "Sucessfull load, entry point is: " << dsp::hex
                       << header->e_entry << dsp::dec;
  return (void*)(header->e_entry);
}

}
