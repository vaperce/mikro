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
#define KERNEL_AS_BEGIN           0xC0000000
// TODO: must be 0xFFFFFFFF
#define KERNEL_AS_END             0xD0000000

#define USER_AS_BEGIN             0x1000
#define USER_AS_END               0xFFFFFFFF

#define KERNEL_LOAD_ADDR          0x10000
// KERNEL_SIZE = 256KB
#define KERNEL_SIZE               0x40000

#define VIRT2PHYS(addr)           ((addr) - KERNEL_AS_BEGIN)

#define KERNEL_PDT_PADDR          (KERNEL_SIZE + KERNEL_LOAD_ADDR)
#define KERNEL_PT_PADDR           (KERNEL_PDT_PADDR + 0x1000)

#define KERNEL_STACKP_PADDR       (KERNEL_PT_PADDR + 0x1000)
#define KERNEL_STACK_VADDR        (KERNEL_STACKP_PADDR + KERNEL_AS_BEGIN + \
                                  0x1000)

#define KERNEL_FREE_START         (KERNEL_STACKP_PADDR + 0x1000)
#define KERNEL_FREE_END           0x3FFFFF

// TODO: must be 256
#define KERNEL_NR_PT              64

#define KERNEL_ZONE_DMA_START     0
#define KERNEL_ZONE_DMA_PAGES     0x1000    // 16MB
#define KERNEL_ZONE_NORMAL_START  0x1000000

#define KERNEL_MIN_MEMORY         0x4000000 // 64MB

#define KERNEL_SMP_PAGE           0x1000

#endif /* !MIKRO64 */
#endif /* !PAGING_MACRO */
