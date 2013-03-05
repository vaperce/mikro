/**
 * \file paging_macro.hh
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief Paging macros for x86
 */

#ifndef PAGING_MACRO
#define PAGING_MACRO

#ifndef MIKRO64
/* i386 case */

// FIXME: prety simple setting, should be more cleverly set
#define KERNEL_AS_OFFSET      0xC0000000
#define KERNEL_AS_SIZE        0x40000000

#define KERNEL_LOAD_ADDR      0x10000
#define KERNEL_SIZE           0x40000 // 256 KB

#define KERNEL_PDT_PADDR      0x50000
#define KERNEL_PT_PADDR       0x51000

#define KERNEL_STACKP_PADDR   0x52000
#define KERNEL_STACK_VADDR    (KERNEL_STACKP_PADDR + KERNEL_AS_OFFSET + 0x1000)

#define KERNEL_FREE_START     (0x53000 + KERNEL_AS_OFFSET)
#define KERNEL_FREE_END       (0x3FFFFF + KERNEL_AS_OFFSET)

#define KERNEL_NR_PT          256

#endif /* !MIKRO64 */
#endif /* !PAGING_HANDLER */
