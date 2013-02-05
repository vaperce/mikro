#!/bin/sh

ARCH=`uname -m`

# You can change the version to the latest available if you want
BINUTILS_VER=2.23
BINUTILS_ARCHIVE=binutils-$BINUTILS_VER.tar.gz
BINUTILS_URL=http://ftp.gnu.org/gnu/binutils/$BINUTILS_ARCHIVE

for i
do
  case $1 in
    --arch=*)
      ARCH="${i##--arch=}"
      ;;
  esac
done

if [ ! -f $BINUTILS_ARCHIVE ]
then
  curl $BINUTILS_URL -o $BINUTILS_ARCHIVE
fi

tar xf $BINUTILS_ARCHIVE
cd binutils-$BINUTILS_VER
./configure --target=$ARCH-mikro-elf --prefix=/usr/local --enable-ld
make && make install

