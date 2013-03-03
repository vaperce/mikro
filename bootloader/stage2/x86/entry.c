/*
 * File: entry.c
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: Entry point of the bootloader
 *
 */

#include <types.hh>
#include <multiboot.h>
#include <elf.h>

#include "logger.h"
#include "memory_map.h"
#include "ata_pio_48.h"
#include "mbr.h"
#include "ext2.h"
#include "abort.h"
#include "utils.h"
#include "multiboot_info.h"

#include "entry.h"

#define KERNEL_NAME "mikro"

// FIXME: find a clever value here
#define KERNEL_IMG_LOAD_ADDR 0x400000

static int loadKernelOnExt2(u64 lba_start)
{
  struct Ext2Infos infos;
  struct Ext2Super spb;
  infos.spb = &spb;
  infos.lba = &lba_start;

  ext2GetSuper(&infos);

  char bgd_buff[1024 << spb.s_log_block_size];
  infos.bgd = (struct Ext2BlockGroupEntry*)&bgd_buff;
  ext2GetBlock(&infos);

  char root_ino_buff[1024 << spb.s_log_block_size];
  struct Ext2Inode* root_ino = ext2GetInode(&infos, root_ino_buff,
                                            EXT2_ROOT_INO);

  char kernel_ino_buff[1024 << spb.s_log_block_size];
  struct Ext2Inode* kernel_ino = ext2GetFileFromDir(&infos, root_ino,
                                                    kernel_ino_buff,
                                                    KERNEL_NAME);
  if (kernel_ino == 0)
    abort("Kernel image not found.");

  ext2ReadFileContent(&infos, kernel_ino, (char*)KERNEL_IMG_LOAD_ADDR);

  return 0;
}

static void* moveKernelCode(char* buff)
{
  Elf32_Ehdr* header = (Elf32_Ehdr*)buff;
  uint16_t entries = header->e_phnum;

  if (strncmp((const char*)header->e_ident, ELFMAG, SELFMAG))
    abort("Kernel Image is not a valid ELF");

  for (uint16_t i = 0; i < entries; i++)
  {
    Elf32_Phdr* ph = (Elf32_Phdr*)(buff + header->e_phoff
                                        + i * header->e_phentsize);
    if (ph->p_type == PT_LOAD)
    {
      // FIXME: Check for memory overlap
      memcpy((void*)ph->p_paddr, buff + ph->p_offset, ph->p_filesz);

      if (ph->p_memsz > ph->p_filesz)
        memset((char*)ph->p_paddr + ph->p_filesz, 0, ph->p_memsz - ph->p_filesz);
    }
  }

  return (void*)(header->e_entry);
}

void entry(struct e820entry* mem_map, u32 entry_number)
{
  log_init();
  log_display_string("Stage 2 - OK\n\n");

  char buff[512];
  enum Drive drv = Master;
  struct BootSector* bsector = (struct BootSector*)buff;
  u32 lba_start = 0;

  readATA(drv, 0, 1, (short*)buff);
  lba_start = findBootable(bsector);

  if (loadKernelOnExt2(lba_start) != 0)
    abort("Kernel loading fail");

  multiboot_info_t info;
  struct multiboot_header* multi_h =
                           findMultibootHeader((char*)KERNEL_IMG_LOAD_ADDR);

  if (multi_h == 0)
    abort("Kernel is not multiboot compliant");
  fillMultibootInfo(multi_h, &info, mem_map, entry_number);

  void* ep = moveKernelCode((char*)KERNEL_IMG_LOAD_ADDR);

  JUMP_TO_KERNEL(MULTIBOOT_BOOTLOADER_MAGIC, &info, ep);

  /* Should never be reached */
  abort("Fail to jump to the kernel code");
}
