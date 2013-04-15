/*
 * File: mp.hh
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: Manipulate the Multi processor struct defined by Intel
 *
 */

#ifndef MP_HH_
# define MP_HH_

# include <types.hh>

# define MP_FLOATING_SIGN "_MP_"
# define MP_TABLE_HEADER_SIGN "PCMP"

namespace smp
{
  struct MPFloating
  {
    char signature[4];
    u32 phys_addr;
    u8 length;
    u8 spec_rev;
    u8 checksum;
    u8 mp_features[5];
  }__attribute__((packed));

  struct MPConfigTableHeader
  {
    char signature[4];
    u16 base_table_len;
    u8 spec_rev;
    u8 checksum;
    char oem_id_str[8];
    char product_id_str[12];
    u32 oem_table_ptr;
    u16 oem_table_size;
    u16 entry_count;
    u32 lapic_addr;
    u16 extended_table_len;
    u8 extended_table_checksum;
    u8 reserved;
  }__attribute__((packed));

  struct MPCpuEntry
  {
    u8 entry_type;
    u8 local_apic_id;
    u8 local_apic_version;
    u8 cpu_usable : 1;
    u8 cpu_bsp : 1;
    u8 cpu_flags : 6;
    u32 cpu_sign;
    u32 cpu_features;
    u32 reserved[2];
  }__attribute__((packed));

  enum MPEntryType
  {
    CPU = 0,
    BUS = 1,
    IOAPIC = 2,
    IO_INT_ASSIGN = 3,
    LO_INT_ASSIGN = 4
  };

# define MP_CPU_ENTRY_SIZE 20
# define MP_BUS_ENTRY_SIZE 8
# define MP_IOAPIC_ENTRY_SIZE 8
# define MP_IO_INT_ENTRY_SIZE 8
# define MP_LO_INT_ENTRY_SIZE 8

# define AP_MAX 256

  class MPManager
  {
    public:
      MPManager();
      ~MPManager();

      void release();
      bool init();

      inline u32 getCpuCount()
      {
        // Add one for the BSP
        return _ap_count + 1;
      }

      inline u32 getBSPApicID()
      {
        return _bsp_apic_id;
      }

      u8 getAPApicID(u32 ap_index)
      {
        if (ap_index >= AP_MAX)
          return 0;
        return _ap_apic_ids[ap_index];
      }

      inline u32 getLocalApicAddr()
      {
        return _lapic_addr;
      }


    private:
      bool _searchFloating();
      bool _searchFloatingInZone(void* addr, size_t len);
      bool _parseConfigTableHeader();
      bool _parseBaseTable();
      bool _parseCPU(char*);
      bool _parseBUS(char*);
      bool _parseIOAPIC(char*);
      bool _parseIOInt(char*);
      bool _parseLOInt(char*);

      struct MPFloating* _mpf;
      struct MPConfigTableHeader* _mcth;

      u32 _lapic_addr;

      u32 _ap_count;
      u8 _bsp_apic_id;
      void* _mpf_page_addr;
      void* _mcth_page_addr;

      static u8 _ap_apic_ids[AP_MAX];

      struct MPEntry
      {
        u8 size;
        bool (MPManager::*parse_function)(char*);
      };

      static struct MPEntry _parse_entry_table[];
  };

}

#endif /* !MP_HH_ */
