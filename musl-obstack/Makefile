include $(TOPDIR)/rules.mk

PKG_NAME:=musl-obstack
PKG_VERSION:=1.2.3
PKG_RELEASE:=1

PKG_SOURCE:=musl-obstack-$(PKG_VERSION).tar.gz
PKG_SOURCE_URL:=https://codeload.github.com/void-linux/musl-obstack/tar.gz/refs/tags/v$(PKG_VERSION)?
PKG_HASH:=9ffb3479b15df0170eba4480e51723c3961dbe0b461ec289744622db03a69395
PKG_BUILD_DIR:=$(BUILD_DIR)/musl-obstack-$(PKG_VERSION)

PKG_MAINTAINER:=Matthew Cather <mattbob4@gmail.com>

PKG_FIXUP:=autoreconf

include $(INCLUDE_DIR)/package.mk

define Package/musl-obstack
  SECTION:=libs
  CATEGORY:=Libraries
  TITLE:=musl-obstack library
  URL:=https://github.com/void-linux/musl-obstack
endef

define Package/musl-obstack/description
  musl-obstack is a standalone implementation of obstack for musl libc systems.
endef

define Build/InstallDev
	$(INSTALL_DIR) $(1)/usr/include
	$(INSTALL_DATA) $(PKG_BUILD_DIR)/obstack.h $(1)/usr/include/
	$(INSTALL_DIR) $(1)/usr/lib
	$(INSTALL_DATA) $(PKG_BUILD_DIR)/.libs/libobstack.a $(1)/usr/lib/
endef

$(eval $(call BuildPackage,musl-obstack))
