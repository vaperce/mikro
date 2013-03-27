/*
 * File: irq_manager_i.hh
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: Irq manager for i386
 *
 */

#ifndef IRQ_MANAGER_I_HH_
# define IRQ_MANAGER_I_HH_

# include <arch_template.hh>
# include <i386/pic_manager.hh>
# include <i386/pit_manager.hh>
# include <irq_common.hh>

# define LIDT(Value)                       \
  __asm__ __volatile__ ("lidt %0" : : "m"(Value) )

# define STI()  \
  __asm__ __volatile__ ("sti" : : )

# define IRQ_VECTOR_SIZE 256

namespace irq
{

  struct RegsDumpI386 : public RegsDump
  {
    u32 ds;
    u32 es;
    u32 fs;
    u32 gs;
    u32 edi;
    u32 esi;
    u32 ebp;
    u32 esp;
    u32 ebx;
    u32 edx;
    u32 ecx;
    u32 eax;
    u32 int_num;
    /* These registers are pushed by the CPU */
    u32 err_code; /* We add a dummy error if needed */
    u32 eip;
    u32 cs;
    u32 eflags;
    u32 esp_prev;
    u32 ss;
  } __attribute((packed));

  struct ErrorCodePageFault
  {
    u8 present : 1;
    u8 wr : 1;
    u8 us : 1;
    u8 rsvd: 1;
    u8 id : 1;
    u8 unused : 3;
  } __attribute((packed));

  template<typename T>
  class IRQManagerImpl
  {
  };

  template<>
  class IRQManagerImpl<i386>
  {
    public:
      void init();
      bool setHandler(u32 num, irq_handler h);

      /* Set get */
      RegsDump* getCurrentRegsDump();
      void setCurrentRegsDump(RegsDump *regs);

      PicManager pic_manager;
      PitManager pit_manager;

    private:
      void _fillIdt(u32 idx, size_t function_addr);
      void _zeroIdt(u32 idx);
      RegsDump *_cur_regs;

      struct Idt
      {
        u32 off_0_15 : 16;
        u32 seg_select : 16;
        u32 constant1 : 8;
        u32 t : 1;
        u32 constant2 : 2;
        u32 d : 1;
        u32 constant3 : 1;
        u32 dpl : 2;
        u32 present : 1;
        u32 off_16_31 : 16;
      } __attribute__((packed));

      struct IdtPtr
      {
        u16 limit;
        u32 base;
      } __attribute__((packed));

      struct Idt _idt_table[IRQ_VECTOR_SIZE];
      struct IdtPtr _idt_ptr;
  };
}

#endif /* !IRQ_MANAGER_I_HH_ */
