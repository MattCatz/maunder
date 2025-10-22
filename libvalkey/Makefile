#
# Copyright (C) 2025 OpenWrt.org
#
# This is free software, licensed under the GNU General Public License v2.
#

include $(TOPDIR)/rules.mk

PKG_NAME:=libvalkey
PKG_VERSION:=0.2.1
PKG_RELEASE:=1

PKG_SOURCE:=$(PKG_NAME)-$(PKG_VERSION).tar.gz
PKG_SOURCE_URL:=https://github.com/valkey-io/libvalkey/archive/refs/tags/$(PKG_VERSION).tar.gz?
PKG_HASH:=bc068b15eeb8f66c3205f55f7bfe1274b79ccced0dd8796e59d62091abeb3645

PKG_MAINTAINER:=Your Name <your.email@example.com>
PKG_LICENSE:=BSD-3-Clause
PKG_LICENSE_FILES:=COPYING

PKG_FIXUP:=autoreconf
PKG_INSTALL:=1
PKG_BUILD_PARALLEL:=1

include $(INCLUDE_DIR)/package.mk

define Package/libvalkey
  SUBMENU:=Database
  SECTION:=libs
  CATEGORY:=Libraries
  TITLE:=Minimalistic C client library for Valkey
  URL:=https://github.com/valkey-io/libvalkey
  DEPENDS:=+LIBVALKEY_TLS:libopenssl
endef

define Package/libvalkey/description
  Libvalkey is a minimalistic C client library for the Valkey database.
endef

CONFIGURE_ARGS += \
	--disable-examples \
	--disable-ssl

MAKE_FLAGS+= PREFIX="/usr"

define Build/InstallDev
	$(INSTALL_DIR) $(1)/usr/include/valkey
	$(CP) $(PKG_INSTALL_DIR)/usr/include/valkey/*.h $(1)/usr/include/valkey/
	$(INSTALL_DIR) $(1)/usr/lib
	$(CP) $(PKG_INSTALL_DIR)/usr/lib/libvalkey.{a,so*} $(1)/usr/lib/
	$(INSTALL_DIR) $(1)/usr/lib/pkgconfig
	$(CP) $(PKG_INSTALL_DIR)/usr/lib/pkgconfig/valkey.pc $(1)/usr/lib/pkgconfig/
endef

define Package/libvalkey/install
	$(INSTALL_DIR) $(1)/usr/lib
	$(CP) $(PKG_INSTALL_DIR)/usr/lib/libvalkey.so* $(1)/usr/lib/
endef

$(eval $(call BuildPackage,libvalkey))