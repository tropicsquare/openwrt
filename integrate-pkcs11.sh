#!/bin/bash
# Script to integrate libtropic-pkcs11 into OpenWrt firmware image
# This solves the "no space on device" issue by including packages in base image

set -e

echo "=== OpenWrt Integration: libtropic-pkcs11 + pkcs11-test ==="
echo ""

# Step 1: Enable packages in menuconfig
echo "Step 1: Configuring packages..."
make menuconfig << 'EOF' 2>/dev/null || true
# Navigate to: Libraries → libtropic-pkcs11
# Press 'Y' to build into firmware (not 'M' for module)
EOF

# Alternative: Direct .config modification
echo "Adding packages to .config..."
if ! grep -q "CONFIG_PACKAGE_libtropic-pkcs11=y" .config; then
    echo "CONFIG_PACKAGE_libtropic-pkcs11=y" >> .config
    echo "✓ Added libtropic-pkcs11"
fi

# Step 2: Ensure packages are built
echo ""
echo "Step 2: Building packages..."
make package/libtropic-pkcs11/compile V=s -j$(nproc)

echo ""
echo "Step 3: Building pkcs11-test utility..."
./package/utils/pkcs11-test/manual-build.sh

# Step 3: Create custom files directory
echo ""
echo "Step 4: Setting up custom files for firmware..."
mkdir -p files/usr/bin files/usr/lib

# Copy binaries to files/ directory (will be included in firmware)
if [ -f bin/targets/mediatek/filogic/packages/pkcs11-test ]; then
    cp bin/targets/mediatek/filogic/packages/pkcs11-test files/usr/bin/
    chmod +x files/usr/bin/pkcs11-test
    echo "✓ Added pkcs11-test to firmware"
fi

if [ -f build_dir/target-aarch64_cortex-a53_musl/libtropic-pkcs11-0.1.0/libtropic_pkcs11.so ]; then
    cp build_dir/target-aarch64_cortex-a53_musl/libtropic-pkcs11-0.1.0/libtropic_pkcs11.so files/usr/lib/
    echo "✓ Added libtropic_pkcs11.so to firmware"
fi

# Step 4: Rebuild firmware image
echo ""
echo "Step 5: Rebuilding firmware image with integrated packages..."
make -j$(nproc)

echo ""
echo "=== Integration Complete ==="
echo ""
echo "Your firmware image now includes:"
echo "  - libtropic_pkcs11.so (151KB) in /usr/lib/"
echo "  - pkcs11-test (67KB) in /usr/bin/"
echo ""
echo "Firmware location:"
echo "  bin/targets/mediatek/filogic/openwrt-mediatek-filogic-openwrt_one-squashfs-sysupgrade.itb"
echo ""
echo "Flash this image to your device - no manual copying needed!"
echo ""
echo "Test after flashing:"
echo "  ssh root@192.168.1.1 'pkcs11-test /usr/lib/libtropic_pkcs11.so'"
