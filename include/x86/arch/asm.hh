/*
 * File: asm.hh
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: ASM inline functions
 *
 */

#ifndef ASM_HH_
# define ASM_HH_

# include <types.hh>

namespace asmf
{
  inline void ltrw(uint16_t tss_selector)
  {
    __asm__ __volatile__ ("ltrw %w0" : : "r" (tss_selector));
  }

namespace mem
{
  inline void lgdt(void* addr)
  {
    __asm__ __volatile__ ("lgdt %0" : : "m" (*(void**)addr));
  }

  inline void invlpg(void* area)
  {
    __asm__ __volatile__ (
      "invlpg (%0) \n"
    :
    : "r" (area)
    :
    );
  }

  inline void reloadCR3()
  {
    __asm__ __volatile__ (
      "mov %%cr3, %%eax \n"
      "mov %%eax, %%cr3 \n"
    :
    :
    : "eax"
    );
  }

}

namespace irq
{
  inline void sti()
  {
    __asm__ __volatile__ ("sti" : : );
  }

  inline void cli()
  {
    __asm__ __volatile__ ("cli" : : );
  }

  inline void lidt(void* addr)
  {
    __asm__ __volatile__ ("lidtw %0" : : "m" (*(void**)addr));
  }

}

namespace regs
{

# define GET_REG(x)                     \
  inline size_t get_##x (void)          \
  {                                     \
    size_t ret;                         \
    __asm__("mov %%" #x ", %0\n\t"      \
            : "=&r" (ret));             \
    return ret;                         \
  }

GET_REG(cr0)
GET_REG(cr1)
GET_REG(cr2)
GET_REG(cr3)
GET_REG(cr4)
GET_REG(ds)
GET_REG(ss)
GET_REG(es)
GET_REG(fs)
GET_REG(gs)

# undef GET_CRX

# define SET_REG(x)                       \
  inline void set_##x (size_t v)          \
  {                                       \
    __asm__("mov %0, %%" #x "\n\t"        \
            : /* No output */             \
            : "r" (v)                     \
            : "memory");                  \
  }

SET_REG(cr0)
SET_REG(cr1)
SET_REG(cr2)
SET_REG(cr3)
SET_REG(cr4)
SET_REG(ds)
SET_REG(ss)
SET_REG(es)
SET_REG(fs)
SET_REG(gs)

# undef SET_CRX

  inline void set_cs(size_t val)
  {
    __asm__ __volatile__ ("pushl %0; pushl $1f; lret; 1:" : : "r" (val));
  }


}

}

#endif /* !ASM_HH_ */
