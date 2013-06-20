/*
 * File: ioapic_manager.hh
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: Manage multiple IOAPICs
 *
 */

#ifndef IOAPIC_MANAGER_HH_
# define IOAPIC_MANAGER_HH_

# include <types.hh>
# include <global_interrupt.hh>

# define IOAPIC_IOREGSEL 0x0
# define IOAPIC_IOWIN 0x10

# define IOAPIC_REG_IOAPICID 0x0
# define IOAPIC_REG_IOAPICVER 0x1
# define IOAPIC_REG_IOAPICARB 0x2
# define IOAPIC_REG_IOREDTBL 0x10

# define IOAPIC_REDIR_OFFSET 16

# define IOAPIC_MASK_IRQ (1 << 16)

namespace smp
{
  class IOAPIC
  {
    public:
      IOAPIC(u8 id, uint_ptr addr, u8 irq_base);
      ~IOAPIC();

      void init();

      u8 getLastIRQ()
      {
        return _last_irq;
      }
      u8 getFirstIRQ()
      {
        return _first_irq;
      }
      u8 getId()
      {
        return _id;
      }

      void mask(u8 intr);
      void unmask(u8 intr);

    private:
      void _setReg(u32 reg, u32 value);
      u32 _getReg(u32 reg);

      u8 _getMaxRedirectionEntry();

      u8 _id;
      u8 _first_irq;
      u8 _last_irq;
      volatile char* _addr;
  };

  class IOAPICManager: public irq::GlobalInterruptManager
  {
    public:
      IOAPICManager();
      ~IOAPICManager();

      virtual void init();
      virtual void disable();
      virtual void mask(u8 intr);
      virtual void unmask(u8 intr);
      void setIOAPICnumber(u8 nb);
      // Take ownership of the IOAPIC
      void addIOAPIC(IOAPIC* ioapic);

    private:
      u8 _max_irq;
      u8 _ioapic_nb;
      IOAPIC** _ioapics;
  };
}

#endif /* !IOAPIC_MANAGER_HH_ */
