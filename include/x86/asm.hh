#ifndef ASM_X86_HH_
# define ASM_X86_HH_

struct AsmX86
{
  static inline void ltrw(uint16_t tss_selector)
  {
    __asm__ __volatile__ ("ltrw %w0" : : "r" (tss_selector));
  }
};

#endif /* ASM_X86_HH_ */
