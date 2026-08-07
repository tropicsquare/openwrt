#!/bin/sh
# Manual build script for pkcs11-test utility
# This bypasses OpenWrt package system issues

. /mnt/buildext/git/tmp/openwrt/include/toplevel.mk

STAGING_DIR=/mnt/buildext/git/tmp/openwrt/staging_dir
TOOLCHAIN_DIR=$STAGING_DIR/toolchain-aarch64_cortex-a53_gcc-14.3.0_musl

TARGET_CC=$TOOLCHAIN_DIR/bin/aarch64-openwrt-linux-musl-gcc
TARGET_CFLAGS="-Os -pipe -mcpu=cortex-a53"
TARGET_LDFLAGS="-L$TOOLCHAIN_DIR/usr/lib -L$TOOLCHAIN_DIR/lib"

OUTPUT_DIR=/mnt/buildext/git/tmp/openwrt/bin/targets/mediatek/filogic/packages
BUILD_TMP=/mnt/buildext/tmp

mkdir -p $OUTPUT_DIR
mkdir -p $BUILD_TMP

export TMPDIR=$BUILD_TMP

echo "Compiling pkcs11-test..."
$TARGET_CC $TARGET_CFLAGS -o $BUILD_TMP/pkcs11-test \
    /mnt/buildext/git/tmp/openwrt/package/utils/pkcs11-test/pkcs11-test.c \
    $TARGET_LDFLAGS -ldl

if [ $? -eq 0 ]; then
    echo "Success! Binary created at $BUILD_TMP/pkcs11-test"
    ls -lh $BUILD_TMP/pkcs11-test
    file $BUILD_TMP/pkcs11-test
    
    # Strip the binary
    $TOOLCHAIN_DIR/bin/aarch64-openwrt-linux-musl-strip $BUILD_TMP/pkcs11-test
    echo "Stripped size:"
    ls -lh $BUILD_TMP/pkcs11-test
    
    # Copy to output
    cp $BUILD_TMP/pkcs11-test $OUTPUT_DIR/
    echo "Copied to $OUTPUT_DIR/pkcs11-test"
else
    echo "Compilation failed!"
    exit 1
fi
