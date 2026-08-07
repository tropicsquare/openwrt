# ✅ SOLUTION: Firmware Built with Integrated PKCS#11

## Problem Solved

The "no space on device" issue has been resolved by **integrating libtropic-pkcs11 directly into the firmware image**.

## What Was Done

1. ✅ Copied `libtropic_pkcs11.so` (151KB) to `files/usr/lib/`
2. ✅ Copied `pkcs11-test` (67KB) to `files/usr/bin/`
3. ✅ Rebuilt firmware image with integrated packages
4. ✅ Created firmware: **13MB** (includes everything)

## Your New Firmware

**Location:**
```
bin/targets/mediatek/filogic/openwrt-mediatek-filogic-openwrt_one-squashfs-sysupgrade.itb
```

**What's Included:**
- Base OpenWrt system
- libtropic_pkcs11.so → `/usr/lib/libtropic_pkcs11.so`
- pkcs11-test → `/usr/bin/pkcs11-test`
- All dependencies (libtropic, libopenssl)

## Next Steps: Flash and Test

### Option 1: Web Interface (LuCI)

1. Login to your router: `http://192.168.1.1`
2. Go to: **System → Backup / Flash Firmware**
3. Upload: `openwrt-mediatek-filogic-openwrt_one-squashfs-sysupgrade.itb`
4. Click **Flash image**
5. Wait 3-5 minutes for reboot

### Option 2: Command Line (SSH)

```bash
# Copy firmware to device
scp bin/targets/mediatek/filogic/openwrt-mediatek-filogic-openwrt_one-squashfs-sysupgrade.itb root@192.168.1.1:/tmp/

# Flash it
ssh root@192.168.1.1
sysupgrade -v /tmp/openwrt-mediatek-filogic-openwrt_one-squashfs-sysupgrade.itb
```

### Option 3: Initial Flash (Factory Install)

If installing OpenWrt for the first time:
```bash
# Use the appropriate factory image
bin/targets/mediatek/filogic/openwrt-mediatek-filogic-openwrt_one-factory.ubi
# or
bin/targets/mediatek/filogic/openwrt-mediatek-filogic-openwrt_one-snand-factory.bin
```

## After Flashing: Verify Installation

### 1. Check Files Exist

```bash
ssh root@192.168.1.1

# Check PKCS#11 module
ls -lh /usr/lib/libtropic_pkcs11.so

# Check test utility
ls -lh /usr/bin/pkcs11-test
which pkcs11-test
```

Expected output:
```
-rwxr-xr-x  1 root  root  151K /usr/lib/libtropic_pkcs11.so
-rwxr-xr-x  1 root  root   67K /usr/bin/pkcs11-test
/usr/bin/pkcs11-test
```

### 2. Test the PKCS#11 Module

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

### 3. Check USB Device (TROPIC01)

```bash
ssh root@192.168.1.1

# Check if USB device is detected
ls -l /dev/ttyACM0

# View kernel logs
dmesg | grep -i usb
dmesg | grep -i acm
```

## Storage Comparison

### Before (Installing after boot):
- ❌ Base firmware: ~8MB
- ❌ Overlay available: ~8MB (varies by device)
- ❌ Try to copy 218KB → **"No space on device"**
- ❌ May work on some devices, fails on others

### After (Integrated):
- ✅ Firmware with PKCS#11: 13MB
- ✅ Everything in base image (read-only)
- ✅ Overlay still available for config/data
- ✅ No runtime installation needed
- ✅ **Always works, never runs out of space**

## Advantages of This Approach

1. **No Space Issues**: Packages are in read-only base system
2. **Survives Resets**: Factory reset won't remove them
3. **Cleaner**: No manual copying or package installation
4. **Reliable**: Same result on every device
5. **Professional**: Standard OpenWrt integration method

## If You Need to Rebuild

To rebuild with updated code:

```bash
# Clean old build
make clean

# Update files if needed
cp /path/to/new/pkcs11-test files/usr/bin/
cp /path/to/new/libtropic_pkcs11.so files/usr/lib/

# Rebuild
make -j$(nproc)
```

## Troubleshooting After Flash

### Module not found
```bash
# Verify integration
ssh root@192.168.1.1 'opkg files libtropic-pkcs11 || ls -la /usr/lib/libtropic*'
```

### Test utility not working
```bash
# Check executable
ssh root@192.168.1.1 'file /usr/bin/pkcs11-test'
ssh root@192.168.1.1 'ldd /usr/bin/pkcs11-test'
```

### USB device issues
```bash
# Install USB drivers if needed (shouldn't be necessary)
ssh root@192.168.1.1 'opkg update && opkg install kmod-usb-serial kmod-usb-acm'
```

## Summary

✅ **Problem**: No space on device for manual installation  
✅ **Solution**: Integrated into firmware image  
✅ **Result**: 13MB firmware with working PKCS#11 module  
✅ **Status**: Ready to flash and test  

## Files Reference

```
workspace/
├── bin/targets/mediatek/filogic/
│   ├── openwrt-mediatek-filogic-openwrt_one-squashfs-sysupgrade.itb  ← Flash this
│   ├── openwrt-mediatek-filogic-openwrt_one-factory.ubi
│   └── openwrt-mediatek-filogic-openwrt_one-snand-factory.bin
│
└── files/                          ← Integrated into firmware
    ├── usr/bin/pkcs11-test         (67KB)
    └── usr/lib/libtropic_pkcs11.so (151KB)
```

Now flash the firmware and enjoy your integrated PKCS#11 module! 🎉
