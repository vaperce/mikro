/*
 * File: cpu_info.hh 
 * Author: Julien Freche <julien.freche@lse.epita.fr> 
 *
 * Description: Retrieve informations about the CPU
 *
 */

#ifndef CPU_INFO_HH_
# define CPU_INFO_HH_

# include <types.hh>

namespace cpu
{
  class CpuInfo
  {
    public:
      CpuInfo()
      {
      }

      virtual void init() = 0;
      virtual u32 getLogicals() = 0;
      virtual u32 getCores() = 0;
      virtual bool isHyperThreaded() = 0;

      virtual void printInfos() = 0;
  };

  extern CpuInfo* info;
}


#endif /* !CPU_INFO_HH_ */
