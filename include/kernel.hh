#ifndef KERNEL_HH
#define KERNEL_HH

#define LOL X86


#define PPCAT_NX(A, B) A ## B
#define PPCAT(A, B) PPCAT_NX(A, B)

#define ARCHDEP(name) PPCAT(name, LOL)


#endif /* KERNEL_HH */
