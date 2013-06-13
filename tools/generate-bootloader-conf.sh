#!/bin/sh

usage()
{
  echo "Generate a config file for the bootloader"
  echo "Usage: $0 bootloader_name output_file daemon_list"
  echo ""
}

if [ $# -lt 3 ]
then
  usage
  exit 0
fi

for i
do
    case $i in
      "--help")
        usage
        exit 0
        ;;
    esac
done

BOOTLOADER=$1
shift
BOOTLOADER_CONFIG_FILE=$1
shift
BOOT_DAEMONS=$@

case $BOOTLOADER in
  "mikrob")
    rm -f $BOOTLOADER_CONFIG_FILE
    for d in $BOOT_DAEMONS
    do
      echo "m $d" >> $BOOTLOADER_CONFIG_FILE
    done
    echo "k mikro $BOOT_CMDLINE" >> $BOOTLOADER_CONFIG_FILE
    echo "b" >> $BOOTLOADER_CONFIG_FILE
    ;;
  "extlinux")
    rm -f $BOOTLOADER_CONFIG_FILE
    echo "DEFAULT mikro" >> $BOOTLOADER_CONFIG_FILE
    echo "LABEL mikro" >> $BOOTLOADER_CONFIG_FILE
    echo "KERNEL mboot.c32" >> $BOOTLOADER_CONFIG_FILE
    APPEND_LINE="APPEND mikro"
    for d in $BOOT_DAEMONS
    do
      APPEND_LINE="$APPEND_LINE --- $d"
    done
    echo "$APPEND_LINE" >> $BOOTLOADER_CONFIG_FILE
    ;;
esac
