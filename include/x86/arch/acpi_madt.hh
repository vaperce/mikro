/*
 * File: acpi_madt.hh
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: Multiple APIC Description Table
 *
 */

#ifndef ACPI_MADT_HH_
# define ACPI_MADT_HH_

# include <arch/acpi_common.hh>
# include <arch/smp_info.hh>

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

  class MADTManager : public smp::SMPInfo, public ACPITable
  {
    public:
      MADTManager();
      ~MADTManager();
      bool init(RSDTManager* rsdt);
      void parseCPUs();

      virtual bool hasIOAPIC()
      {
        // FIXME
        return true;
      }

      virtual bool hasAPIC()
      {
        // FIXME
        return true;
      }

      virtual uint_ptr getAPICAddr()
      {
        // FIXME: Handle x86_64 with LAPIC override
        struct Madt* madt_ptr = getTableAddr<struct Madt*>();
        return madt_ptr->local_interrupt_controller_addr;
      }

      virtual u32 getCpuCount()
      {
        return _cpu_count;
      }

      virtual u8 getAPICId(u8 cpu)
      {
        return _apic_ids[cpu];
      }

    private:
      u32 _cpu_count;
      u8* _apic_ids;
  };
}

#endif /* !ACPI_MADT_HH_ */
