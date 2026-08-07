![OpenWrt logo](include/logo.png)

## OpenWrt with TROPIC01 Support

This fork of OpenWrt adds support for the **TROPIC01** secure element, enabling
secure storage and hardware-based cryptographic operations on OpenWrt-compatible
devices. The TROPIC01 is an auditable secure element / hardware root-of-trust
designed by Tropic Square that provides:

- Hardware-accelerated cryptographic operations
- True random number generation (TRNG)
- Secure data, credentials and keys storage
- Cryptographic-based identification and authentication of embedded devices

This fork includes the **libtropic** library and **lt-util** command-line utility,
allowing OpenWrt devices to leverage TROPIC01's secure element capabilities through
both SPI (via MikroBus on OpenWrt One) and USB dongle interfaces.

**Use cases:** Secure IoT deployments and supply chains protection, hardware-backed
data signing, secure boot and secure update, cryptographic keys management,
and applications requiring certified random number generation.

---

OpenWrt Project is a Linux operating system targeting embedded devices. Instead
of trying to create a single, static firmware, OpenWrt provides a fully
writable filesystem with package management. This frees you from the
application selection and configuration provided by the vendor and allows you
to customize the device through the use of packages to suit any application.
For developers, OpenWrt is the framework to build an application without having
to build a complete firmware around it; for users this means the ability for
full customization, to use the device in ways never envisioned.

Sunshine!

## Download

Built firmware images are available for many architectures and come with a
package selection to be used as WiFi home router. To quickly find a factory
image usable to migrate from a vendor stock firmware to OpenWrt, try the
*Firmware Selector*.

* [OpenWrt Firmware Selector](https://firmware-selector.openwrt.org/)

If your device is supported, please follow the **Info** link to see install
instructions or consult the support resources listed below.

## 

An advanced user may require additional or specific package. (Toolchain, SDK, ...) For everything else than simple firmware download, try the wiki download page:

* [OpenWrt Wiki Download](https://openwrt.org/downloads)

## Development

To build your own firmware you need a GNU/Linux, BSD or macOS system (case
sensitive filesystem required). Cygwin is unsupported because of the lack of a
case sensitive file system.

### Requirements

You need the following tools to compile OpenWrt, the package names vary between
distributions. A complete list with distribution specific packages is found in
the [Build System Setup](https://openwrt.org/docs/guide-developer/build-system/install-buildsystem)
documentation.

```
binutils bzip2 diff find flex gawk gcc-6+ getopt grep install libc-dev libz-dev
make4.1+ perl python3.7+ rsync subversion unzip which
```

### Quickstart

1. Run `./scripts/feeds update -a` to obtain all the latest package definitions
   defined in feeds.conf / feeds.conf.default

2. Run `./scripts/feeds install -a` to install symlinks for all obtained
   packages into package/feeds/

3. Run `make menuconfig` to select your preferred configuration for the
   toolchain, target system & firmware packages.

4. Run `make` to build your firmware. This will download all sources, build the
   cross-compile toolchain and then cross-compile the GNU/Linux kernel & all chosen
   applications for your target system.

### TROPIC01 Feature Set — Custom Packages

This fork adds the following packages on top of upstream OpenWrt:

| Package | Location | Version | Description |
|---------|----------|---------|-------------|
| `libtropic` | `package/libs/libtropic` | 3.0.0 | TROPIC01 SDK — SPI/USB transport, ECC, R-MEM, TRNG |
| `lt-util` | `package/libs/lt-util` | 0.1.0 | CLI tool — key generation, cert provisioning, secure storage |
| `libtropic-pkcs11` | `package/libs/libtropic-pkcs11` | 0.1.0 | PKCS#11 module exposing TROPIC01 keys as a token |
| `pkcs11-helper` | `package/libs/pkcs11-helper` | 1.30.0 | PKCS#11 helper library (OpenVPN dependency) |
| `pkcs11-provider` | `package/libs/pkcs11-provider` | 0.6 | OpenSSL 3.x PKCS#11 provider (for AWS IoT / OpenSSL apps) |
| `coreMQTT` | `package/libs/coreMQTT` | 2.3.1 | FreeRTOS coreMQTT 3.1.1 client library |
| `openvpn` | `package/network/vpn/openvpn` | upstream + patches | OpenVPN with PKCS#11 support + TROPIC01 procd tuning |
| `tropic01-aws` | `package/utils/tropic01-aws` | 0.1.0 | AWS IoT Core MQTT client — publishes telemetry via TROPIC01 mTLS |
| `opensc` | `package/utils/opensc` | 0.26.0 | `pkcs11-tool` for slot inspection and key management |
| `pkcs11-test` | `package/utils/pkcs11-test` | 1.0.0 | Minimal PKCS#11 smoke-test utility |

---

### Hardware Requirements

- **SoC board**: OpenWrt One (MediaTek MT7622, aarch64 cortex-a53) — tested.
  Any OpenWrt-compatible aarch64 board works with minor DTS changes.
- **TROPIC01-ES Mikroe Click** wired to the MikroBus connector:
  - SPI bus: `/dev/spidev2.0` at 1 MHz
  - Chip-select GPIO: `/dev/gpiochip0` pin **25**
- (Optional) **TROPIC01 USB dongle** — auto-detected via `kmod-usb-acm`

---

### Build — Step by Step

#### 1. Prerequisites

```sh
# Debian / Ubuntu
sudo apt-get install -y build-essential clang flex bison g++ gawk \
  gcc-multilib gettext git libncurses-dev libssl-dev python3-distutils \
  python3-setuptools rsync swig unzip zlib1g-dev file wget
```

Full dependency list: [OpenWrt Build System Setup](https://openwrt.org/docs/guide-developer/build-system/install-buildsystem)

#### 2. Clone and Initialise Feeds

```sh
git clone https://github.com/<your-org>/openwrt.git
cd openwrt
./scripts/feeds update -a
./scripts/feeds install -a
```

#### 3. Select Target and Packages with `menuconfig`

```sh
make menuconfig
```

Navigate through the menus and set the following:

| Menu path | Setting |
|-----------|---------|
| **Target System** | `MediaTek Ralink ARM` |
| **Subtarget** | `Filogic 8x0 (MT798x)` |
| **Target Profile** | `OpenWrt One` |
| Kernel modules → SPI Support | `kmod-spi-dev` ✓ |
| Kernel modules → USB Support | `kmod-usb-acm` ✓ *(USB dongle only)* |
| Libraries | `libtropic` ✓ |
| Libraries | `lt-util` ✓ |
| Libraries | `libtropic-pkcs11` ✓ |
| Libraries | `pkcs11-helper` ✓ |
| Libraries | `pkcs11-provider` ✓ *(AWS IoT / OpenSSL 3.x apps)* |
| Libraries | `coreMQTT` ✓ *(AWS IoT only)* |
| Network → VPN | `openvpn-openssl` ✓ *(VPN use case)* |
| Utilities | `tropic01-aws` ✓ *(AWS IoT use case)* |
| Utilities | `opensc` ✓ *(optional: pkcs11-tool)* |
| Utilities | `pkcs11-test` ✓ *(optional: smoke tests)* |

Save and exit (`S` → `Exit`).

> **Tip**: Use `make defconfig` after `menuconfig` to fill in defaults for
> unset options.

#### 4. Build

```sh
# Full firmware image (parallel)
make -j$(nproc)

# Build a single package only
make package/libs/libtropic/compile V=s
make package/libs/libtropic-pkcs11/compile V=s
make package/utils/tropic01-aws/compile V=s
```

The firmware image appears at `bin/targets/<target>/<subtarget>/`.

#### 5. Flash

```sh
# Via LuCI web interface: System → Backup / Flash Firmware
# Or via sysupgrade over SSH:
scp bin/targets/.../...-sysupgrade.bin root@<router-ip>:/tmp/
ssh root@<router-ip> 'sysupgrade /tmp/*-sysupgrade.bin'
```

---

### Post-Build Configuration

#### Verify TROPIC01 Connectivity

```sh
ssh root@<router-ip> 'lt-util -l'
# Expected: lines containing "LT_OK"
```

#### OpenVPN with Hardware Key

1. Copy `tropic01-client.ovpn.example` → `tropic01-client.conf` and fill in
   `<VPN_SERVER_IP>`, your CA cert, device cert, and TLS static key.
2. Deploy to the router:
   ```sh
   scp tropic01-client.conf root@<router-ip>:/etc/openvpn/
   ```
3. Find the PKCS#11 object ID:
   ```sh
   ssh root@<router-ip> \
     'openvpn --show-pkcs11-ids /usr/lib/libtropic_pkcs11.so 2>&1' \
     | grep "Serialized id"
   ```
4. Patch `pkcs11-id` in the conf file with the value from step 3.
5. Start OpenVPN:
   ```sh
   ssh root@<router-ip> '/etc/init.d/openvpn enable && /etc/init.d/openvpn start'
   ```

See [TROPIC01_VPN_ROUTER_SETUP.md](TROPIC01_VPN_ROUTER_SETUP.md) for the full
provisioning workflow.

#### AWS IoT Core

Configure the UCI options on the router:

```sh
uci set tropic01-aws.main.endpoint='<your-id>.iot.<region>.amazonaws.com'
uci set tropic01-aws.main.client_id='tropic01-router'
uci set tropic01-aws.main.topic='dt/tropic01-router/messages/events/'
uci set tropic01-aws.main.telemetry_interval='300'  # seconds
uci commit tropic01-aws
```

Deploy credentials (generated during provisioning):

```sh
# Amazon Root CA
scp AWS/AmazonRootCA1.pem root@<router-ip>:/etc/ssl/tropic01-aws/

# Device certificate (obtained from AWS IoT Console after CSR registration)
scp <device-cert>.pem.crt root@<router-ip>:/etc/ssl/tropic01-aws/device.pem
```

Run the provisioning script once to generate the device key in TROPIC01:

```sh
ssh root@<router-ip> 'tropic01-aws-provision'
```

Start the service:

```sh
ssh root@<router-ip> '/etc/init.d/tropic01-aws enable && /etc/init.d/tropic01-aws start'
```

See [TROPIC01_SOLUTION_DESCRIPTION.md](TROPIC01_SOLUTION_DESCRIPTION.md) for
the complete AWS IoT provisioning guide.

#### OpenSSL PKCS#11 Provider

The `pkcs11-provider` package installs an OpenSSL 3.x provider that exposes
TROPIC01 keys as standard OpenSSL key objects.  The configuration file is
deployed to `/etc/ssl/tropic01-aws/openssl-aws.cnf`.  Activate it per-process:

```sh
OPENSSL_CONF=/etc/ssl/tropic01-aws/openssl-aws.cnf \
  openssl pkey -engine pkcs11 -inform engine -in "pkcs11:id=%01;type=private" -text
```

---

### Configuration File Reference

| File on Router | Purpose |
|---------------|---------|
| `/etc/openvpn/tropic01-pkcs11-client.conf` | OpenVPN client config (PKCS#11 auth) |
| `/etc/openvpn/ca.crt` | VPN server CA certificate |
| `/etc/openvpn/ta.key` | TLS static key (HMAC firewall) |
| `/etc/ssl/tropic01-aws/openssl-aws.cnf` | OpenSSL PKCS#11 provider config |
| `/etc/ssl/tropic01-aws/AmazonRootCA1.pem` | Amazon Root CA for AWS IoT TLS |
| `/etc/ssl/tropic01-aws/device.pem` | Device certificate (PEM) |
| `/etc/config/tropic01-aws` | UCI config — endpoint, topic, interval |

---

### Detailed Guides

| Guide | Topic |
|-------|-------|
| [TROPIC01_VPN_ROUTER_SETUP.md](TROPIC01_VPN_ROUTER_SETUP.md) | End-to-end VPN provisioning workflow |
| [TROPIC01_SOLUTION_DESCRIPTION.md](TROPIC01_SOLUTION_DESCRIPTION.md) | Architecture overview and AWS IoT setup |
| [TROPIC01_PKCS11_OPENVPN.md](TROPIC01_PKCS11_OPENVPN.md) | PKCS#11 patch details for OpenVPN |
| [PKCS11_IMPLEMENTATION_SUMMARY.md](PKCS11_IMPLEMENTATION_SUMMARY.md) | PKCS#11 module implementation notes |
| [PKCS11_DATA_OPERATIONS.md](PKCS11_DATA_OPERATIONS.md) | R-MEM data read/write via PKCS#11 |
| [CONTRIBUTING.md](CONTRIBUTING.md) | How to contribute |
| [SECURITY.md](SECURITY.md) | Vulnerability reporting |

### Related Repositories

The main repository uses multiple sub-repositories to manage packages of
different categories. All packages are installed via the OpenWrt package
manager called `opkg`. If you're looking to develop the web interface or port
packages to OpenWrt, please find the fitting repository below.

* [LuCI Web Interface](https://github.com/openwrt/luci): Modern and modular
  interface to control the device via a web browser.

* [OpenWrt Packages](https://github.com/openwrt/packages): Community repository
  of ported packages.

* [OpenWrt Routing](https://github.com/openwrt/routing): Packages specifically
  focused on (mesh) routing.

* [OpenWrt Video](https://github.com/openwrt/video): Packages specifically
  focused on display servers and clients (Xorg and Wayland).

## Support Information

For a list of supported devices see the [OpenWrt Hardware Database](https://openwrt.org/supported_devices)

### Documentation

* [Quick Start Guide](https://openwrt.org/docs/guide-quick-start/start)
* [User Guide](https://openwrt.org/docs/guide-user/start)
* [Developer Documentation](https://openwrt.org/docs/guide-developer/start)
* [Technical Reference](https://openwrt.org/docs/techref/start)

### Support Community

* [Forum](https://forum.openwrt.org): For usage, projects, discussions and hardware advise.
* [Support Chat](https://webchat.oftc.net/#openwrt): Channel `#openwrt` on **oftc.net**.

### Developer Community

* [Bug Reports](https://bugs.openwrt.org): Report bugs in OpenWrt
* [Dev Mailing List](https://lists.openwrt.org/mailman/listinfo/openwrt-devel): Send patches
* [Dev Chat](https://webchat.oftc.net/#openwrt-devel): Channel `#openwrt-devel` on **oftc.net**.

## License

OpenWrt is licensed under GPL-2.0
