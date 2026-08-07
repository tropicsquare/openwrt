# pkcs11-test - Lightweight PKCS#11 Testing Utility

A minimal testing tool for PKCS#11 modules on OpenWrt (67KB stripped binary).

## Description

This utility provides basic testing capabilities for PKCS#11 modules without the overhead of full tools like OpenSC's pkcs11-tool. It's specifically designed for embedded environments where space is limited.

## Features

- Load and initialize PKCS#11 modules
- Display module information (version, manufacturer, description)
- Verify basic PKCS#11 functionality
- Minimal dependencies (only libdl)
- Small footprint (67KB stripped)

## Building

Due to OpenWrt package system complexities with local-only source files, this utility is built using a direct cross-compilation approach:

```bash
cd /path/to/openwrt
./package/utils/pkcs11-test/manual-build.sh
```

The script:
1. Uses the OpenWrt cross-compiler (`aarch64-openwrt-linux-musl-gcc`)
2. Compiles `pkcs11-test.c` with minimal flags
3. Strips the binary to reduce size
4. Outputs to `bin/targets/mediatek/filogic/packages/pkcs11-test`

## Installation

Copy the compiled binary to your OpenWrt device:

```bash
scp bin/targets/mediatek/filogic/packages/pkcs11-test root@192.168.1.1:/usr/bin/
ssh root@192.168.1.1 'chmod +x /usr/bin/pkcs11-test'
```

## Usage

```bash
pkcs11-test /path/to/module.so
```

Example:
```bash
pkcs11-test /usr/lib/libtropic_pkcs11.so
```

## Expected Output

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

## Files

- **pkcs11-test.c**: Source code (5.7KB)
- **manual-build.sh**: Build script
- **Makefile**: OpenWrt package definition (currently has build issues with local source)

## Technical Details

### Architecture
- Target: aarch64 (ARM Cortex-A53)  
- Toolchain: gcc-14.3.0 with musl libc
- Format: ELF 64-bit LSB executable
- Interpreter: /lib/ld-musl-aarch64.so.1

### Compilation Flags
- `-Os`: Optimize for size
- `-pipe`: Use pipes instead of temporary files
- `-mcpu=cortex-a53`: Target CPU optimization
- `-ldl`: Link against libdl for dynamic loading

### Binary Size
- Unstripped: 73KB
- Stripped: 67KB

## Troubleshooting

### "error while loading shared libraries: libdl.so.2"
The musl libc on OpenWrt includes libdl functionality in libc itself. This error shouldn't occur with the cross-compiled binary.

### "cannot dynamically load executable"
Ensure the binary has execute permissions:
```bash
chmod +x /usr/bin/pkcs11-test
```

### Module loading fails
Check that the PKCS#11 module path is correct and the module is installed:
```bash
ls -lh /usr/lib/libtropic_pkcs11.so
file /usr/lib/libtropic_pkcs11.so
```

## Alternative Approach: Standard OpenWrt Package

The Makefile attempts to create a standard OpenWrt package, but encounters "Nothing to be done for 'compile'" issues. The manual build script works around this by directly invoking the cross-compiler.

If the OpenWrt package build system is updated to support local-source-only packages properly, the standard approach would be:

```bash
make package/pkcs11-test/compile
make package/pkcs11-test/install
```

## License

GPL-2.0 (matching OpenWrt licensing)

## Author

Created for testing libtropic-pkcs11 on OpenWrt systems.
