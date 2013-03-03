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

#include "elf_loader.h"

static int elfValidateLoadAddr(size_t begin_addr,
                               size_t end_addr,
                               struct e820entry* mem_map,
                               u32 entry_number)
{
  for (u32 i = 0; i < entry_number; i++)
  {
    if (mem_map[i].type == E820_FREE)
    {
      if (begin_addr >= mem_map[i].addr &&
          end_addr <= (mem_map[i].addr + mem_map[i].len))
          return 1;
    }
  }

  return 0;
}

ELF_EHDR* elfLoad(struct Ext2Infos* info, struct Ext2Inode* k_ino,
                  struct e820entry* mem_map, u32 entry_number)
{
  /* Load only the first block, it is probably enough for header and PH */
  char buff[1024 << info->spb->s_log_block_size];
  int ret = ext2ReadFileBlock(info, k_ino, buff, 0);
  ELF_EHDR* header = (ELF_EHDR*)buff;

  if (ret != 0)
    abort("Unable to read ELF Header");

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
      if (elfValidateLoadAddr(ph->p_paddr - ph->p_offset,
                              k_ino->i_size,
                              mem_map, entry_number))
        ph_to_load = ph;
      count_load++;
    }
  }

  /* We can safely load the whole elf file at the requested area directly */
  if (count_load == 1 && ph_to_load)
  {
    ext2ReadFileContent(info, k_ino,
                        (char*)(ph_to_load->p_paddr - ph_to_load->p_offset));
    if (ph_to_load->p_memsz > ph_to_load->p_filesz)
      memset((char*)ph_to_load->p_paddr + ph_to_load->p_filesz, 0,
             ph_to_load->p_memsz - ph_to_load->p_filesz);

    /* Kernel should be loaded by now */
    return (ELF_EHDR*)(ph_to_load->p_paddr - ph_to_load->p_offset);
  }

  // FIXME: if this case happen, we must load first the elf file
  // and then copy code to the right place
  abort("Unable to load Kernel directly");
  return 0;
}
