/*
 * File: mp.cc
 * Author: Julien Freche <julien.freche@lse.epita.fr> 
 *
 * Description: Manipulate the Multi processor struct defined by Intel
 *
 */

#include <logger.hh>

#include <x86/mp.hh>

namespace smp
{

MPManager::MPManager()
  : _mpf (0)
{
}

bool MPManager::init()
{
  return (_searchFloating() && _parseConfigTableHeader());
}

size_t MPManager::_getEBDAFromBDA()
{
  // FIXME: Get virtual addr here, when paging is activated
  u16* ebda_base_addr = (u16*)BDA_EBDA_BASE_ADDR;
  return ebda_base_addr[0] << 4;
}

bool MPManager::_searchFloatingInZone(size_t addr, size_t len)
{
  char* addr_ptr = (char*)addr;

  for ( ; len; len--, addr_ptr++)
  {
    /* Could be the signature */
    if (addr_ptr[0] == MP_FLOATING_SIGN[0])
    {
      if (addr_ptr[1] == MP_FLOATING_SIGN[1] &&
          addr_ptr[2] == MP_FLOATING_SIGN[2] &&
          addr_ptr[3] == MP_FLOATING_SIGN[3])
      {
        /* Yup, we found it */
        _mpf = (struct MPFloating*)addr_ptr;
        return true;
      }
    }
  }
  return false;
}

bool MPManager::_searchFloating()
{
  /* 
   * According to the spec, search in:
   * 1/ the first 1K of the EBDA
   * 2/ 639K - 640K
   * 3/ 0xf0000 - 0xfffff
   */

  size_t ebda_addr = _getEBDAFromBDA();

  if (ebda_addr)
    if (_searchFloatingInZone(ebda_addr, 0x400))
        return true;

  // FIXME: Get virtual addr here, when paging is activated
  if (_searchFloatingInZone(0x400 * 639, 0x400))
    return true;

  // FIXME: Get virtual addr here, when paging is activated
  if (_searchFloatingInZone(0xF0000, 0x10000))
    return true;

  return false;
}

bool MPManager::_parseConfigTableHeader()
{
  if (!_mpf)
    return false;

  log::verbose("MP") << "Multiprocessor Specification v1." << _mpf->spec_rev;

  /* MP Configuration Table present */
  if (!_mpf->mp_features[0])
  {
    if (_mpf->phys_addr)
    {
      _mcth = (struct MPConfigTableHeader*)_mpf->phys_addr;
      if (_mcth->signature[0] == MP_TABLE_HEADER_SIGN[0] &&
          _mcth->signature[1] == MP_TABLE_HEADER_SIGN[1] &&
          _mcth->signature[2] == MP_TABLE_HEADER_SIGN[2] &&
          _mcth->signature[3] == MP_TABLE_HEADER_SIGN[3])
      {
        return true;
      }
    }
  }
  /* Default configuration must be loaded */
  /* FIXME: Handle the default config */
  else
  {
    log::err("MP") << "Default config not supported";
    return false;
  }

  log::err("MP") << "Invalid MP Floating stucture";
  return false;
}

}
