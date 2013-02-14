#!/bin/sh

usage()
{
  echo "Create a virtual disk with a ext2 partition and a valid MBR"
  echo "Usage: $0 virtual_disk"
  echo ""
}

if [ $# -lt 1 ]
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

IMG_FILE=$1
MKFS_EXT2=fuse-ext2.mke2fs
FDISK="fdisk -e"
SECTOR_BEFORE_EXT2=63

if [ ! -f $IMG_FILE ]; then
	tmp_file1=`mktemp XXXXXX`
  dd if=/dev/zero of=$tmp_file1 count=$SECTOR_BEFORE_EXT2 bs=512
	tmp_file2=`mktemp XXXXXX`
	dd if=/dev/zero of=$tmp_file2 count=10000 bs=1024
	$MKFS_EXT2 -T ext2 -F -b 1024 $tmp_file2 || exit 1
	cat $tmp_file1 $tmp_file2 > $IMG_FILE
	rm -f $tmp_file1 $tmp_file2
  echo "y
  edit 1
  83
  n
  $SECTOR_BEFORE_EXT2
  20000
  write
  quit
  " | $FDISK $IMG_FILE
fi

