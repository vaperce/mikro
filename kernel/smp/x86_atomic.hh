/**
 * \file x86_atomic.hh
 * \author Victor Aperce <vaperce@gmail.com>
 * \brief Every atomic assembly operations that can be usefull for x86
 *	  archictecture
 */

#ifndef ATOMIC_HH
#define ATOMIC_HH

/**
 * \class Atomic
 * \brief Every atomic assembly operations that can be usefull for x86
 *	  archictecture
 */
struct Atomic
{
  /**
   * \func xadd
   * \brief compute an atomic exchanged add (cf Intel Manual)
   *
   * \param src source
   * \param dest dstination
   */
  static inline void xadd(int src, int *dest)
  {
    __asm__ __volatile__ ( \
      "lock xadd %0, %1\n" \
      : "+r" (src), "+m" (*dest) \
      : \
      );
  }

  /**
   * \func inc
   * \brief compute an atomic add (a <- a + 1)
   *
   * \param a input and output
   */
  static inline void inc(int *a)
  {
    __asm__ __volatile__ ( \
      "lock incl %0\n" \
      : "+m" (*a) \
      );
  }

  /**
   * \func dec
   * \brief compute an atomic add (a <- a + 1)
   *
   * \param a input and output
   */
  static inline void dec(int *a)
  {
    __asm__ __volatile__ ( \
      "lock decl %0\n" \
      : "+m" (*a) \
      );
  }


  /**
   * \func add
   * \brief compute an atomic add (b <- a + b)
   *
   * \param a input
   * \param b input and output
   */
  static inline void add(int a, int *b)
  {
    __asm__ __volatile__ ( \
      "lock addl %1, %0\n" \
      : "+m" (*b) \
      : "ir" (a) \
      );
  }

  /**
   * \func sub
   * \brief compute an atomic sub (b <- a - b)
   *
   * \param a input
   * \param b input and output
   */
  static inline void sub(int a, int *b)
  {
    __asm__ __volatile__ ( \
      "lock subl %1, %0\n" \
      : "+m" (*b) \
      : "ir" (a) \
      );
  }

  /**
   * \func xchg
   * \brief exchange a register and memory
   *
   * \param a register
   * \param b memory
   */
  static inline void xchg(int a, int *b)
  {
    __asm__ __volatile__ ( \
      "xchgl %0, %1\n" \
      : "+r" (a), "+m" (*b) \
      : \
      );
  }

  /**
   * \func cmpxchg8
   * \brief compare a and b and exchange c register and memory (8b version)
   *
   * \param a register
   * \param b register
   * \param c memory
   */
  static inline void cmpxchg8(int a, int b, int *c)
  {
    __asm__ __volatile__ ( \
      "cmpxchgb %1, %0\n" \
      : "+m" (*c) \
      : "r" (b), "al" (a) \
      );
  }

  /**
   * \func cmpxchg16
   * \brief compare a and b and exchange c register and memory (16b version)
   *
   * \param a register
   * \param b register
   * \param c memory
   */
  static inline void cmpxchg16(int a, int b, int *c)
  {
    __asm__ __volatile__ ( \
      "cmpxchgw %1, %0\n" \
      : "+m" (*c) \
      : "r" (b), "ax" (a) \
      );
  }

  /**
   * \func cmpxchg32
   * \brief compare a and b and exchange c register and memory (32b version)
   *
   * \param a register
   * \param b register
   * \param c memory
   */
  static inline void cmpxchg32(int a, int b, int *c)
  {
    __asm__ __volatile__ ( \
      "cmpxchgl %1, %0\n" \
      : "+m" (*c) \
      : "r" (b), "eax" (a)\
      );
  }

  #ifdef MIKRO64

  /**
   * \func cmpxchg64
   * \brief compare a and b and exchange c register and memory (64b version)
   *
   * \param a register
   * \param b register
   * \param c memory
   */
  static inline void cmpxchg64(long a, long b, long *c)
  {
    __asm__ __volatile__ ( \
      "cmpxchgq %1, %0\n" \
      : "+m" (*c) \
      : "r" (b), "rax" (a) \
      );
  }

  #endif /* MIKRO64 */

  /**
   * \func asm_pause
   * \brief pause instruction used in spinlock (cf Intel Manual)
   */
  static inline void asm_pause()
  {
    __asm__ __volatile__ ( \
      "pause\n" \
      : \
      : \
      );
  }

  /**
   * \func asm_mbarrier
   * \brief memory barrier instruction (cf Intel Manual)
   */
  static inline void asm_mbarrier()
  {
    __asm__ __volatile__ (\
      "mfence\n" \
      : \
      : \
      );
  }

};

#endif /* !ATOMIC_HH */
