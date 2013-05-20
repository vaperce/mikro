/*
 * File: acpi_madt.cc
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: Multiple APIC Description Table
 *
 */

#include <arch/acpi_rsdt.hh>

#include <arch/acpi_madt.hh>

namespace acpi
{

MADTManager madt;

MADTManager::MADTManager()
  : _cpu_count (0)
{
}

MADTManager::~MADTManager()
{
  if (_apic_ids)
    delete[] _apic_ids;
}

bool MADTManager::init(RSDTManager* rsdp)
{
  _apic_ids = new u8[MAX_CPU_NUMBER];
  if (!_apic_ids)
    return false;
  return findACPITable(rsdp, ACPI_MADT_SIGN_STR);
}

void MADTManager::parseCPUs()
{
  struct Madt* madt_ptr = getTableAddr<struct Madt*>();
  int len = madt_ptr->header.len - sizeof (struct ACPIHeader) - 2 * sizeof (u32);
  char* ctrl_ptr = &(madt_ptr->interrupt_controllers[0]);

  while (len)
  {
    struct MadtController* ctrl = (struct MadtController*)(ctrl_ptr);

    if (ctrl->type == ACPI_MADT_CTRL_CPU)
    {
      struct MadtCPUController* ctrl_cpu = (struct MadtCPUController*)(ctrl);

      if (ctrl_cpu->flags & ACPI_MADT_CPU_ENABLE)
        _apic_ids[_cpu_count++] = ctrl_cpu->apic_id;
    }

    len -= ctrl->len;
    ctrl_ptr += ctrl->len;
  }
}

}
