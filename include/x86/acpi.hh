/*
 * File: acpi.hh 
 * Author: Julien Freche <julien.freche@lse.epita.fr> 
 *
 * Description: ACPI operations
 *
 */

#ifndef ACPI_HH_
# define ACPI_HH_

# include <x86/acpi_rsdp.hh>
# include <x86/acpi_rsdt.hh>
# include <x86/acpi_madt.hh>

namespace acpi
{
  void init();

  extern RSDPManager rsdp;
  extern RSDTManager rsdt;
  extern MADTManager madt;
};

#endif /* !ACPI_HH_ */
