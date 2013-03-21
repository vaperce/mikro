/*
 * File: acpi_madt.hh 
 * Author: Julien Freche <julien.freche@lse.epita.fr> 
 *
 * Description: Multiple APIC Description Table
 *
 */

#ifndef ACPI_MADT_HH_
# define ACPI_MADT_HH_

# include <x86/acpi_common.hh>

# define MAX_CPU_NUMBER 256

# define ACPI_MADT_SIGN_STR "APIC"

# define ACPI_MADT_CTRL_CPU 0
# define ACPI_MADT_CPU_ENABLE 0x1

namespace acpi
{
  class RSDTManager;

  struct Madt
  {
    struct ACPIHeader header;
    u32 local_interrupt_controller_addr;
    u32 flags;
    char interrupt_controllers[];
  };

  struct MadtController
  {
    u8 type;
    u8 len;
  };

  struct MadtCPUController
  {
    struct MadtController header;
    u8 acpi_id;
    u8 apic_id;
    u32 flags;
  };

  class MADTManager
  {
    public:
      MADTManager();
      void init(RSDTManager* rsdt);
      void parseCPUs();

      inline u32 getCPUCount()
      {
        return _cpu_count;
      }

      inline u8 getAPICid(u32 cpu)
      {
        return _apic_ids[cpu];
      }

    private:
      u32 _cpu_count;
      static u8 _apic_ids[MAX_CPU_NUMBER];

      struct Madt* _madt_ptr;
  };
}

#endif /* !ACPI_MADT_HH_ */
