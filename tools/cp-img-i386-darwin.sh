#!/bin/sh

IMG=$1
MNT=$2
FILE=$3

# Attach the img as a virtual disk
DISK=`hdiutil attach $IMG -nomount | tail -n 1 | cut -f 1`

# Mount the disk
fuse-ext2 -o force $DISK $MNT

# It takes some times to actually mount the disk...  
sleep 1

# Copy file
cp $FILE $MNT

# unmount the virtual disk
hdiutil detach $DISK
