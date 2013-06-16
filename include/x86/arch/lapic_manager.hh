/*
 * File: lapic_manager.hh
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: Manage the local apic for each CPU
 *
 */

#ifndef LAPIC_MANAGER_HH_
# define LAPIC_MANAGER_HH_

# include <types.hh>

# define IA32_APIC_BASE_MSR 0x1b

# define LAPIC_PENDING_IPI (1 << 12)

# define LAPIC_ICR_LOW 0x300
# define LAPIC_ICR_HIGH 0x310

# define LAPIC_ID 0x20

namespace smp
{
  class LAPICManager
  {
    public:
      enum DeliveryMode
      {
        Fixed = 0,
        Low = 1,
        SMI = 2,
        // Entry 3 is reserved
        NMI = 4,
        INIT = 5,
        StartUP = 6
      };

      enum DestinationMode
      {
        Physical = 0,
        Virtual = 1
      };

      enum Level
      {
        Deassert = 0,
        Assert = 1
      };

      enum TriggerMode
      {
        Edge = 0,
        Level = 1
      };

      enum DestinationShortand
      {
        NoShorthand = 0,
        Self = 1,
        All = 2,
        AllButSelf = 3
      };

      LAPICManager(void* addr);
      ~LAPICManager();
      void sendIPI(u8 cpu_apic_id,
                   enum DestinationShortand destination_shorthand,
                   enum DestinationMode destination_mode,
                   enum DeliveryMode delivery_mode,
                   u8 vector);
      u32 getAPICId()
      {
        return _getReg(LAPIC_ID);
      }

      static uint_ptr getLAPICAddr();

    private:
      void _setReg(u32 reg, u32 value);
      u32 _getReg(u32 reg);

      volatile char* _addr;
  };

  extern LAPICManager* lapic;
};

#endif /* !LAPIC_MANAGER_HH_ */
