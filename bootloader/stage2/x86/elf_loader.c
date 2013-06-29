/*
 * File: elf_loader.c
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: Useful operations on elf format
 *
 */

#include "memory_map.h"
#include "abort.h"
#include "ext2.h"
#include "utils.h"
#include "allocator.h"

#include "elf_loader.h"


static int elfValidateLoadAddr(size_t begin_addr,
                               size_t end_addr,
                               struct e820entry* mem_map,
                               u32 entry_number)
{
  if (begin_addr < MEM_UPPER)
    abort("Loading of kernel in low mem is not supported");

  for (u32 i = 0; i < entry_number; i++)
    if (mem_map[i].type == E820_FREE)
      if (begin_addr >= mem_map[i].addr &&
          end_addr <= (mem_map[i].addr + mem_map[i].len))
          return 1;

  return 0;
}

ELF_EHDR* elfLoadCopy(struct Ext2Infos* info, struct Ext2Inode* k_ino,
                      void** kernel_end_addr,
                      struct e820entry* mem_map, u32 entry_number)
{
  char buff[k_ino->i_size];
  ELF_EHDR* header = (ELF_EHDR*)buff;

  log_display_number((u32)buff, 16);
  ext2ReadFileContent(info, k_ino, buff, 0, k_ino->i_size);

  uint16_t entries = header->e_phnum;

  for (uint16_t i = 0; i < entries; i++)
  {
    ELF_PHDR* ph = (ELF_PHDR*)(buff + header->e_phoff
                                    + i * header->e_phentsize);

    if (ph->p_type == PT_LOAD)
    {
      if (!elfValidateLoadAddr(ph->p_paddr, ph->p_memsz, mem_map, entry_number))
        abort("Kernel cannot be loaded in a reserved area");

      memcpy((void*)ph->p_paddr, buff + ph->p_offset, ph->p_filesz);
      memset((char*)ph->p_paddr + ph->p_filesz, 0, ph->p_memsz - ph->p_filesz);

      *kernel_end_addr = MAX(*kernel_end_addr, (void*)(ph->p_paddr + ph->p_memsz));
    }
  }

  return header;
}

ELF_EHDR* elfLoad(struct Ext2Infos* info, struct Ext2Inode* k_ino,
                  void** kernel_end_addr,
                  struct e820entry* mem_map, u32 entry_number)
{
  /* Load only the first block, it is probably enough for header and PH */
  char buff[1024 << info->spb->s_log_block_size];
  ext2ReadFileContent(info, k_ino, buff, 0, 1024 << info->spb->s_log_block_size);
  ELF_EHDR* header = (ELF_EHDR*)buff;


  if (strncmp((const char*)header->e_ident, ELFMAG, SELFMAG))
    abort("Kernel Image is not a valid ELF");

  if (header->e_phoff > (1024u << info->spb->s_log_block_size))
    // FIXME: This case is unlikely but can be handled
    abort("Program Header is not in the first page");

  uint16_t entries = header->e_phnum;
  u8 count_load = 0;
  ELF_PHDR* ph_to_load = 0;

  for (uint16_t i = 0; i < entries; i++)
  {
    ELF_PHDR* ph = (ELF_PHDR*)(buff + header->e_phoff
                                    + i * header->e_phentsize);

    if (ph->p_type == PT_LOAD)
    {
      size_t begin_addr = ph->p_paddr - ph->p_offset;

      if (elfValidateLoadAddr(begin_addr,
                              begin_addr + k_ino->i_size,
                              mem_map, entry_number))
        ph_to_load = ph;
      count_load++;
    }
  }

  /* We can safely load the whole elf file at the requested area directly */
  if (count_load == 1 && ph_to_load)
  {
    ext2ReadFileContent(info, k_ino,
                        (char*)(ph_to_load->p_paddr - ph_to_load->p_offset),
                        0,
                        k_ino->i_size);
    if (ph_to_load->p_memsz > ph_to_load->p_filesz)
      memset((char*)ph_to_load->p_paddr + ph_to_load->p_filesz, 0,
             ph_to_load->p_memsz - ph_to_load->p_filesz);

    *kernel_end_addr = (void*)(ph_to_load->p_paddr + ph_to_load->p_memsz);

    /* Kernel should be loaded by now */
    return (ELF_EHDR*)(ph_to_load->p_paddr - ph_to_load->p_offset);
  }

  return elfLoadCopy(info, k_ino, kernel_end_addr, mem_map, entry_number);
}
