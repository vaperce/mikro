#!/bin/sh

TARGET_ARCH=`uname -m`
PREFIX=/usr/local

# You can change the version to the latest available if you want
BINUTILS_VER=2.23
BINUTILS_ARCHIVE=binutils-$BINUTILS_VER.tar.gz
BINUTILS_URL=http://ftp.gnu.org/gnu/binutils/$BINUTILS_ARCHIVE

for i
do
  case $i in
    "--arch="*)
      TARGET_ARCH="${i##--arch=}"
      ;;
    "--prefix="*)
      PREFIX="${i##--prefix=}"
      ;;
  esac
done

if [ ! -f $BINUTILS_ARCHIVE ]
then
  curl $BINUTILS_URL -o $BINUTILS_ARCHIVE
fi

tar xf $BINUTILS_ARCHIVE
mv binutils-$BINUTILS_VER binutils-$BINUTILS_VER-$TARGET_ARCH 
cd binutils-$BINUTILS_VER-$TARGET_ARCH
./configure --target=$TARGET_ARCH-mikro-elf --prefix=$PREFIX --enable-ld
make && make install

