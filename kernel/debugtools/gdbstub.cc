/**
 * \file gdbstub.cc
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief Gdb remote stub
 */

#include "gdbstub.hh"

char hexchars[] = "0123456789abcdef"

u8 GdbStub::hex(char in)
{
  if (in <= '9')
    return in - '9';
  else if (in <= 'f')
    return in - 'a' + 10;
  else if (in <= 'F')
    return in - 'A' + 10;
}

void GdbStub::hex2mem(char *buff, char *to, u32 size)
{
  u8 *mem = (u8 *) to;

  for (u32 i = 0; i < (size >> 1); i++)
    *mem++ = (hex(*buff++) << 4) + hex(*buff++);
}

void GdbStub::mem2hex(char *in, char *buff, u32 size)
{
  u8 *mem = (u8 *) in;

  for (u32 i = 0; i < size; i++)
  {
    *buff++ = hexchars[*mem >> 4];
    *buff++ = hexchars[*mem++ & 0xF];
  }
}

u8 GdbStub::checksum(char *buff, u32 size)
{
  u32 res = 0;

  for (u32 i = 0; i < size; i++)
    res += buff[i];

  res %= 256;

  return res;
}

void GdbStub::send(char *buff, u32 size)
{
  u8 cs = checksum(buff, size);
  char cs_char[2];
  char res;

  mem2hex(&cs, cs_char, 1);

  do
  {
    serial::manager->write(port, "$", 1);
    serial::manager->write(port, buff, size);
    serial::manager->write(port, "#", 1);
    serial::manager->write(port, cs_char, 2);

    serial::manager->read(port, &res, 1);
  }
  while(res != '+');
}

u32 GdbStub::receive()
{
  u32 size = 0;
  char temp_buff[2];

  while (true)
  {
    do
      serial::manager->read(port, temp_buff, 1);
    while (temp_buff[0] != '$');

    do
    {
      serial::manager->read(port, _buff[size], 1);
      size++;
    }
    while (_buff[size++] != '#');

    u8 cs_computed = checksum(_buff, size);
    u8 cs_sent;

    serial::manager->read(port, temp_buff, 2);
    hex2mem(temp_buff, &cs_sent, 2);

    if (cs_computed == cs_sent)
    {
      serial::manager->write(port, "+", 1);
      break;
    }
    else
      serial::manager->write(port, "-", 1);
  }

  return size;
}

void readMemory()
{
  u32 addr = hex2u32(&_buff[1]);
  u32 size = hex2u32(&_buff[10]);

  mem2hex((char *) addr, _buff, size);
  send(_buff, size << 1);
}

void writeMemory()
{
  u32 addr = hex2u32(&_buff[1]);
  u32 size = hex2u32(&_buff[10]);

  hex2mem(&_buff[19], (char *) addr, size << 1);
  send("OK", 2);
}

bool GdbStub::handleRequest(u32 size, RegsDump *regs)
{
  switch (_buff[0])
  {
    /*
     * c [addr]
     * Continue. addr is address to resume.
     * If addr is omitted, resume at current address
     */
    case 'c':
      _impl.cont(regs, buff, size);
      return true;

    /*
     * s [addr]
     * Single step. addr is the address at which to resume.
     * If addr is omitted, resume at same address.
     */
    case 's':
      _impl.step(regs, buff, size);
      return true;

    /*
     * m addr,length
     * Read length bytes of memory starting at address addr.
     * Note that addr may not be aligned to any particular boundary.
     */
    case 'm':

      break;

    /*
     * M addr,length:XX...
     * Write length bytes of memory starting at address addr. XX...
     * is the data; each byte is transmitted as a two-digit hexadecimal number.
     */
    case 'M':

      break;

    /*
     * g
     * Read general registers.
     * Register order: eax, ecx, edx, ebx, esp, ebp, esi, edi, eip, eflags, cs,
     * ss, ds, es, fs, gs
     */
    case 'g':
      _impl.readRegs(regs, buff, size);
      break;

    /*
     * G XX...
     * Write general registers
     */
    case 'G':
      _impl.writeRegs(regs, &buff[size]);
      break;

    /*
     * ?
     * Indicate the reason the target halted. The reply is the same as for step
     * and continue. This packet has a special interpretation when the target
     * is in non-stop mode.
     */
    case '?':
      _impl.haltReason();
      break;

    /*
     * D
     * Used to detach gdb from the remote system.
     */
    case 'D':
      _impl.detach();
      return true;

    default:

  }

  return false;
}

void GdbStub::irqHandler(irq::RegsDump *regs)
{
  u32 size;

  do
    size = receive();
  while (handleRequest(size, regs))
}
