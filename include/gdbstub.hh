/**
 * \file gdbstub.hh
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief Gdb remote stub
 */

class GdbStub
{
  public:
    void init();

    static u8 hex(char in);
    static void hex2mem(char *buff, char *to, u32 size);
    static void mem2hex(char *in, char *buff, u32 size);

    static u32 hex2u32(char *buff)
    {
      u32 res;
      hex2mem(buff, &res, 8);

      return res;
    }

    static u64 hex2u64(char *buff)
    {
      u64 res;
      hex2mem(buff, &res, 16);

      return res;
    }


  private:
    char _buff[1024];
    GdbStubImpl<ARCH_GENERIC> _impl;

    void handle_request(u32 size);
};
