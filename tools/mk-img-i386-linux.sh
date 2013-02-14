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
SECTOR_BEFORE_EXT2=63

if [ ! -f $IMG_FILE ]; then
	tmp_file1=`mktemp XXXXXX`
	dd if=/dev/zero of=$tmp_file1 count=$SECTOR_BEFORE_EXT2 bs=512
	tmp_file2=`mktemp XXXXXX`
	dd if=/dev/zero of=$tmp_file2 count=10K bs=1024
	mkfs.ext2 -F -b1024 $tmp_file2 || exit 1
	cat $tmp_file1 $tmp_file2 > $IMG_FILE
	rm -f $tmp_file1 $tmp_file2
  sfdisk -qf $IMG_FILE > /dev/null 2>&1 <<- EOF
		# partition table of $IMG_FILE
		unit: sectors

    $(IMG_FILE)1 : start=       $SECTOR_BEFORE_EXT2, size=    20000, Id=83, bootable
    $(IMG_FILE)2 : start=        0, size=        0, Id= 0, bootable
    $(IMG_FILE)3 : start=        0, size=        0, Id= 0, bootable
    $(IMG_FILE)4 : start=        0, size=        0, Id= 0, bootable
EOF
fi

