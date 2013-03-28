/*
 * File: asm.hh
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: ASM inline functions
 *
 */

#ifndef ASM_HH_
# define ASM_HH_

namespace asmf
{
  inline void ltrw(uint16_t tss_selector)
  {
    __asm__ __volatile__ ("ltrw %w0" : : "r" (tss_selector));
  }

namespace mem
{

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

# define GET_CRX(x)                     \
  inline size_t get_cr##x (void)        \
  {                                     \
    size_t ret;                         \
    __asm__("mov %%cr" #x ", %0\n\t"    \
            : "=&r" (ret));             \
    return ret;                         \
  }

GET_CRX(0)
GET_CRX(1)
GET_CRX(2)
GET_CRX(3)
GET_CRX(4)

# undef GET_CRX

# define SET_CRX(x)                       \
  inline void set_cr##x (size_t v)        \
  {                                       \
    __asm__("mov %0, %%cr" #x "\n\t"      \
            : /* No output */             \
            : "r" (v)                     \
            : "memory");                  \
  }

SET_CRX(0)
SET_CRX(1)
SET_CRX(2)
SET_CRX(3)
SET_CRX(4)

# undef SET_CRX

}

}

#endif /* !ASM_HH_ */
