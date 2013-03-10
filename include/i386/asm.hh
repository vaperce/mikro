#ifndef ASM_I_HH_
# define ASM_I_HH_

# include <types.hh>

struct AsmI386
{

# define GET_CRX(x)                     \
  static uint32_t get_cr##x (void) \
  {                                     \
    uint32_t ret;                       \
    __asm__("movl %%cr" #x ", %0\n\t"        \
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
  static void set_cr##x (uint32_t v) \
  {                                       \
    __asm__("movl %0, %%cr" #x "\n\t"          \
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

};

#endif /* ASM_I_HH_ */
