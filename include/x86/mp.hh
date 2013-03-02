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

# define BDA_PADDR 0x400
# define BDA_EBDA_BASE_ADDR 0x40E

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

  class MPManager
  {
    public:
      MPManager();
      bool init();

    private:
      size_t _getEBDAFromBDA();
      bool _searchFloating();
      bool _searchFloatingInZone(size_t addr, size_t len);
      bool _parseConfigTableHeader();

      struct MPFloating* _mpf;
      struct MPConfigTableHeader* _mcth;
  };

}

#endif /* !MP_HH_ */
