.code32
.org 0x1000

.set VGA_MEM, 0xb8000
.set LINE_NUMBER, 25
.set CLMN_NUMBER, 80
.set DEFAULT_ATTR, 0x07

.globl _start # Useless but avoid a warning from ld
_start:

  xor %eax, %eax
  xor %ebx, %ebx
  mov $VGA_MEM, %ecx

line:
  cmp $LINE_NUMBER, %eax
  je write

column:
  cmp $CLMN_NUMBER, %ebx
  je end_column

  movb $0, (%ecx)
  inc %ecx
  movb $DEFAULT_ATTR, (%ecx)
  inc %ecx

  inc %ebx
  jmp column

end_column:
  inc %eax
  xor %ebx, %ebx
  jmp line

write:
  movb $'S', 0xb8000 
  movb $'t', 0xb8000 + 2
  movb $'a', 0xb8000 + 4
  movb $'g', 0xb8000 + 6
  movb $'e', 0xb8000 + 8
  movb $'2', 0xb8000 + 10
  movb $' ', 0xb8000 + 12
  movb $'-', 0xb8000 + 14
  movb $' ', 0xb8000 + 16
  movb $'O', 0xb8000 + 18
  movb $'K', 0xb8000 + 20

loop:
  jmp loop
