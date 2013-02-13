#!/bin/sh

MKFS_EXT2=fuse-ext2.mke2fs
FDISK="fdisk -e"
IMG_FILE=i386-mikro-hdd.img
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

# Copy the stage1 without erasing the partition data.
#dd if=stage1.bin of=$IMG_FILE conv=notrunc bs=1 count=440
# Copy the stage2 on the sector 2.
#dd if=stage2.bin of=$IMG_FILE conv=notrunc seek=1 obs=512

