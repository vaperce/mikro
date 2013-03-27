/*
 * File: gdt_manager.hh
 * Author: Julien Freche <julien.freche@lse.epita.fr> 
 *
 * Description: Class that manages the gdt
 *
 */

#ifndef GDT_MANAGER_HH_
# define GDT_MANAGER_HH_

# include <types.hh>

# define SEG_SELECTOR(Index, Table, RPL)  \
  ((Index << 3) | (Table << 2) | RPL)

# define LGDT(Value)                      \
  asm volatile ("lgdt %0" : : "m" (Value))

# define SET_DS(Value)                   \
  asm volatile ("movl %0, %%ds" : : "r" (Value))

# define SET_SS(Value)                   \
  asm volatile ("movl %0, %%ss" : : "r" (Value))

# define SET_ES(Value)                   \
  asm volatile ("movl %0, %%es" : : "r" (Value))

# define SET_FS(Value)                   \
  asm volatile ("movl %0, %%fs" : : "r" (Value))

# define SET_GS(Value)                   \
  asm volatile ("movl %0, %%gs" : : "r" (Value))

# define SET_CS(Value)                   \
  asm volatile ("pushl %0; pushl $1f; lret; 1:" : : "r" (Value))

# define GDT_TYPE_CODE 0x8
# define GDT_TYPE_DATA_WRITE 0x2
# define GDT_DPL_0 0x0
# define GDT_DPL_3 0x60
# define GDT_PRESENT 0x80
# define GDT_NOT_SYSTEM 0x10

# define GDT_GRANULARITY_BYTE 0
# define GDT_GRANULARITY_PAGE 1

# define GDT_CODE_ACCESS (GDT_TYPE_CODE | \
                          GDT_DPL_0 | \
                          GDT_NOT_SYSTEM)
# define GDT_DATA_ACCESS (GDT_TYPE_DATA_WRITE | \
                          GDT_DPL_0 | \
                          GDT_NOT_SYSTEM)

/* FIXME: must be 255? */
# define GDT_SIZE 10

class GDTManager
{
  public:
    void initDefaultGDT();
    void setGate(u32 index, u32 base, u32 limit, u8 access, u8 granularity);
    void applyGDT();

  private:
    template <typename T>
    struct GDTPtr
    {
      u16 limit;
      T base_addr;
    } __attribute__((packed));

    struct GDTEntry
    {
      u16 seg_limit_0_15;
      u16 base_addr_0_15;
      u8 base_addr_16_23;
      u8 access:7;
      u8 present:1;
      u8 seg_limit_16_19:4;
      u8 avl:1;
      u8 l:1;
      u8 granularity:1;
      u8 op_size:1;
      u8 base_addr_24_31;
    } __attribute__((packed));

# ifdef MIKRO64
    struct GDTPtr<u64> _gdt_ptr;
# else
    struct GDTPtr<u32> _gdt_ptr;
# endif

    struct GDTEntry _gdt[GDT_SIZE];

};

#endif /* !GDT_MANAGER_HH_ */

