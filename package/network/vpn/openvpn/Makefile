#
# Copyright (C) 2026 OpenWrt.org
#
# This is free software, licensed under the GNU General Public License v2.
# See /LICENSE for more information.
#

include $(TOPDIR)/rules.mk

PKG_NAME:=openvpn
PKG_VERSION:=2.6.12
PKG_RELEASE:=1

PKG_SOURCE:=$(PKG_NAME)-$(PKG_VERSION).tar.gz
PKG_SOURCE_URL:=https://swupdate.openvpn.net/community/releases/
PKG_HASH:=skip

PKG_CPE_ID:=cpe:/a:openvpn:openvpn
PKG_MAINTAINER:=OpenWrt Team
PKG_LICENSE:=GPL-2.0-only
PKG_LICENSE_FILES:=COPYING

PKG_FIXUP:=autoreconf
PKG_INSTALL:=1
PKG_BUILD_PARALLEL:=1
PKG_BUILD_FLAGS:=gc-sections

include $(INCLUDE_DIR)/package.mk

define Package/openvpn/default
  SECTION:=net
  CATEGORY:=Network
  SUBMENU:=VPN
  TITLE:=OpenVPN
  URL:=https://openvpn.net/
  DEPENDS:=+libpthread +kmod-tun
endef

define Package/openvpn_openssl
  $(Package/openvpn/default)
  TITLE += (openssl+pkcs11)
  DEPENDS += +libopenssl +pkcs11-helper +PACKAGE_libtropic-pkcs11:libtropic-pkcs11
  VARIANT:=openssl
  DEFAULT_VARIANT:=1
endef

define Package/openvpn_openssl/description
  OpenVPN built with OpenSSL and pkcs11-helper, enabling hardware-backed
  TLS client authentication through the TROPIC01 secure element.

  Private keys are generated inside TROPIC01 and never exposed. OpenVPN
  accesses them via /usr/lib/libtropic_pkcs11.so at runtime.

  See /etc/openvpn/tropic01-pkcs11-client.conf for a complete example.
endef

define Package/openvpn_openssl/conffiles
/etc/openvpn/
/etc/config/openvpn
endef

define Package/openvpn_wolfssl
  $(Package/openvpn/default)
  TITLE += (wolfssl)
  DEPENDS += +libwolfssl
  VARIANT:=wolfssl
endef

define Package/openvpn_wolfssl/description
  OpenVPN built with wolfSSL for a smaller footprint.
  PKCS11 hardware-key support is NOT available in this variant.
endef

define Package/openvpn_wolfssl/conffiles
/etc/openvpn/
/etc/config/openvpn
endef

CONFIGURE_ARGS += \
	--disable-debug \
	--disable-lz4 \
	--disable-lzo \
	--disable-plugin-auth-pam \
	--disable-plugin-down-root \
	--disable-selinux \
	--disable-systemd \
	--enable-iproute2 \
	--enable-small \
	--with-iproute-path=/sbin/ip

ifeq ($(BUILD_VARIANT),openssl)
  CONFIGURE_ARGS += \
	--with-crypto-library=openssl \
	--enable-pkcs11 \
	--with-pkcs11-helper
  TARGET_CFLAGS += -I$(STAGING_DIR)/usr/include/pkcs11-helper-1.0
  TARGET_LDFLAGS += -lpkcs11-helper
  CONFIGURE_VARS += \
	LIBCAPNG_CFLAGS="" \
	LIBCAPNG_LIBS="" \
	PKCS11_HELPER_CFLAGS="-I$(STAGING_DIR)/usr/include/pkcs11-helper-1.0" \
	PKCS11_HELPER_LIBS="-lpkcs11-helper"
endif

ifeq ($(BUILD_VARIANT),wolfssl)
  CONFIGURE_ARGS += \
	--with-crypto-library=wolfssl \
	--disable-pkcs11
  CONFIGURE_VARS += \
	LIBCAPNG_CFLAGS="" \
	LIBCAPNG_LIBS=""
endif

define Package/openvpn_openssl/install
	$(INSTALL_DIR) $(1)/usr/sbin
	$(INSTALL_BIN) $(PKG_INSTALL_DIR)/usr/sbin/openvpn $(1)/usr/sbin/openvpn
	$(INSTALL_DIR) $(1)/etc/openvpn
	$(INSTALL_DIR) $(1)/etc/init.d
	$(INSTALL_BIN) ./files/openvpn.init $(1)/etc/init.d/openvpn
	$(INSTALL_DIR) $(1)/etc/hotplug.d/iface
	$(INSTALL_DATA) ./files/openvpn.hotplug $(1)/etc/hotplug.d/iface/20-openvpn
	$(INSTALL_DIR) $(1)/etc/config
	$(INSTALL_CONF) ./files/openvpn.config $(1)/etc/config/openvpn
	$(INSTALL_DATA) ./files/tropic01-pkcs11-client.conf \
		$(1)/etc/openvpn/tropic01-pkcs11-client.conf
endef

define Package/openvpn_wolfssl/install
	$(INSTALL_DIR) $(1)/usr/sbin
	$(INSTALL_BIN) $(PKG_INSTALL_DIR)/usr/sbin/openvpn $(1)/usr/sbin/openvpn
	$(INSTALL_DIR) $(1)/etc/openvpn
	$(INSTALL_DIR) $(1)/etc/init.d
	$(INSTALL_BIN) ./files/openvpn.init $(1)/etc/init.d/openvpn
	$(INSTALL_DIR) $(1)/etc/hotplug.d/iface
	$(INSTALL_DATA) ./files/openvpn.hotplug $(1)/etc/hotplug.d/iface/20-openvpn
	$(INSTALL_DIR) $(1)/etc/config
	$(INSTALL_CONF) ./files/openvpn.config $(1)/etc/config/openvpn
endef

$(eval $(call BuildPackage,openvpn_openssl))
$(eval $(call BuildPackage,openvpn_wolfssl))
