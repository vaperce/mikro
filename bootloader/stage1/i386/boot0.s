.code16 # A x86 CPU starts in real mode (16 bit)

.org 0 # BIOS will load this code in a separate segment starting at 0
       # The location of this segment in physical memory is 0x7c0

mov $0x7c0, %ax
mov %ax, %ds # Set ds to 0x7c0 to access data in this segment

mov $0x7000, %ax
mov %ax, %ss # Set ss to 0x7000, this is the stack segment
mov $0xff00, %sp # Set the stack pointer to an arbitrary value in the segment

mov $'!', %al
mov $0x0e, %ah
int $0x10

. = 0x200 - 2 # The total size of this program must be 0x200 (512 bytes)
.word 0xAA55 # Magic number for the bios
