/*
 * File: gdt_manager.hh
 * Author: Julien Freche <julien.freche@lse.epita.fr> 
 *
 * Description: Class that manages the gdt
 *
 */

#ifndef GDT_MANAGER_HH_
# define GDT_MANAGER_HH_

# include "../types.hh"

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

# define GDT_SIZE 3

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
      u8 access;
      u8 granularity;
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

