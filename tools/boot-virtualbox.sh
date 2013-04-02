#!/bin/sh

MIKRO_HDD_UUID="64e74b0a-404d-459c-8ba3-c1647d36a27f"
MIKRO_VM_NAME="MikroTest"
GDB="gdbelf"
TIME_TO_BOOT=5

rm -f mikro.vdi
VBoxManage convertdd ../build-i386/mikro-i386-hdd.img mikro.vdi --format VDI
VBoxManage internalcommands sethduuid mikro.vdi $MIKRO_HDD_UUID
VBoxManage startvm $MIKRO_VM_NAME
sleep $TIME_TO_BOOT
$GDB ../build-i386/kernel/mikro
rm -f mikro.vdi
