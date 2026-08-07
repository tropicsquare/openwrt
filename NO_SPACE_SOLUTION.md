# Solving "No Space on Device" for libtropic-pkcs11

## Problem

When trying to copy libtropic-pkcs11 files to an OpenWrt device:
- `scp` fails with "No space left on device"
- Device has limited flash storage (typically 16-128MB)
- Overlay filesystem is full

## Solutions (Choose One)

### ⭐ Solution 1: Build Into Firmware (RECOMMENDED)

Integrate packages directly into the firmware image instead of installing later.

#### Quick Method

```bash
# Run the integration script
chmod +x integrate-pkcs11.sh
./integrate-pkcs11.sh
```

#### Manual Method

1. **Add files to firmware:**
   ```bash
   mkdir -p files/usr/bin files/usr/lib
   
   # Copy compiled binaries
   cp bin/targets/mediatek/filogic/packages/pkcs11-test files/usr/bin/
   cp build_dir/target-aarch64_cortex-a53_musl/libtropic-pkcs11-0.1.0/libtropic_pkcs11.so files/usr/lib/
   
   chmod +x files/usr/bin/pkcs11-test
   ```

2. **Rebuild firmware:**
   ```bash
   make -j$(nproc)
   ```

3. **Flash the new image:**
   ```bash
   # Your firmware is now at:
   bin/targets/mediatek/filogic/openwrt-mediatek-filogic-openwrt_one-squashfs-sysupgrade.itb
   ```

**Benefits:**
- ✅ No storage issues - included in base image
- ✅ Survives reboots without overlay
- ✅ Cleaner installation
- ✅ More reliable

---

### Solution 2: Free Space on Device

If you must install to an existing device:

#### Check Current Usage
```bash
ssh root@192.168.1.1 'df -h'
```

#### Remove Unused Packages
```bash
# List installed packages
ssh root@192.168.1.1 'opkg list-installed'

# Remove largest unused packages (examples)
ssh root@192.168.1.1 'opkg remove wpad-basic-mbedtls'  # 400KB
ssh root@192.168.1.1 'opkg remove luci-*'              # Varies
ssh root@192.168.1.1 'opkg remove kmod-ipt-*'          # IPTables modules
```

#### Clear Package Cache
```bash
ssh root@192.168.1.1 'rm -rf /tmp/opkg-lists/*'
ssh root@192.168.1.1 'rm -rf /tmp/luci-*'
```

#### Then Copy Files
```bash
# Only 218KB needed total
scp bin/targets/mediatek/filogic/packages/pkcs11-test root@192.168.1.1:/usr/bin/
ssh root@192.168.1.1 'chmod +x /usr/bin/pkcs11-test'

# If libtropic_pkcs11.so is not already installed:
scp build_dir/target-aarch64_cortex-a53_musl/libtropic-pkcs11-0.1.0/libtropic_pkcs11.so root@192.168.1.1:/usr/lib/
```

---

### Solution 3: Use External Storage

Mount USB or SD card for additional space:

```bash
# On device
ssh root@192.168.1.1

# Format and mount USB drive
opkg update
opkg install block-mount kmod-usb-storage kmod-fs-ext4
mkfs.ext4 /dev/sda1
mkdir -p /mnt/usb
mount /dev/sda1 /mnt/usb

# Copy files to USB
# Then symlink or use from there
```

---

### Solution 4: Optimize Binary Size

Strip even more from binaries:

```bash
# Re-strip with aggressive options
aarch64-openwrt-linux-musl-strip -s \
    bin/targets/mediatek/filogic/packages/pkcs11-test

aarch64-openwrt-linux-musl-strip -s \
    build_dir/target-aarch64_cortex-a53_musl/libtropic-pkcs11-0.1.0/libtropic_pkcs11.so

# Check new sizes
ls -lh bin/targets/mediatek/filogic/packages/pkcs11-test
ls -lh build_dir/target-aarch64_cortex-a53_musl/libtropic-pkcs11-0.1.0/libtropic_pkcs11.so
```

---

## Comparison

| Solution | Space Required | Reliability | Complexity |
|----------|----------------|-------------|------------|
| **Build into firmware** | 0 (integrated) | ⭐⭐⭐⭐⭐ | Low |
| Free space on device | 218KB | ⭐⭐⭐ | Medium |
| External storage | 0 (on USB) | ⭐⭐⭐⭐ | Medium |
| Optimize binaries | ~150KB | ⭐⭐⭐ | Low |

## File Sizes

```
libtropic_pkcs11.so:  151KB
pkcs11-test:          67KB
---
Total needed:         218KB
```

## Recommended Workflow

1. **Development/Testing**: Use Solution 1 (build into firmware)
   - Fastest iteration
   - Most reliable
   - No deployment issues

2. **Production**: Also use Solution 1
   - Everything in base image
   - No runtime space issues
   - Consistent deployment

3. **Emergency Fix**: Use Solution 2 (free space)
   - Only if can't reflash firmware
   - Temporary solution

## After Integration

Test the installation:
```bash
ssh root@192.168.1.1 'pkcs11-test /usr/lib/libtropic_pkcs11.so'
```

Expected output:
```
PKCS#11 Module Test
==================

Loading module: /usr/lib/libtropic_pkcs11.so
✓ Module loaded successfully
✓ C_GetFunctionList succeeded
✓ C_Initialize succeeded

Module Information:
  Cryptoki Version: 2.40
  Manufacturer ID:  Tropic Square
  Library Description: Tropic PKCS#11 Module
  Library Version:  0.1

✓ C_Finalize succeeded

All tests passed!
```

## Additional Resources

- OpenWrt Files Directory: https://openwrt.org/docs/guide-developer/build-system/use-buildsystem#custom_files
- Image Builder: https://openwrt.org/docs/guide-user/additional-software/imagebuilder
- Overlay Filesystem: https://openwrt.org/docs/techref/filesystems
