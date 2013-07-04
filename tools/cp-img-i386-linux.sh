#!/bin/sh

usage()
{
  echo "Copy files easily to a virtual disk"
  echo "Usage: $0 virtual_disk mount_point files_to_copy"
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

IMG=$1
shift
MNT=$1
shift
FILES=$@

# Add the offset to the ext2 partition
sudo mount -oloop,offset=32256 $IMG $MNT
sudo cp -R $FILES $MNT
sleep 1
sudo umount $MNT

