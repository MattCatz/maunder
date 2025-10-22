include $(TOPDIR)/rules.mk

PKG_NAME:=lvgl
PKG_VERSION:=9.2.2
PKG_RELEASE:=3

PKG_SOURCE:=$(PKG_NAME)-$(PKG_VERSION).tar.gz
PKG_SOURCE_URL:=https://codeload.github.com/lvgl/lvgl/tar.gz/v$(PKG_VERSION)?
PKG_HASH:=129b4e00e06639fa79d7e8a6cab3c1ecce2445b1a246652ccd34f22e7b17ad6f

PKG_MAINTAINER:=Matthew Cather <mattbob4@gmail.com>
PKG_LICENSE:=MIT
PKG_LICENSE_FILES:=LICENCE.txt

CMAKE_INSTALL:=1

PKG_BUILD_FLAGS:=lto

include $(INCLUDE_DIR)/package.mk
include $(INCLUDE_DIR)/cmake.mk

CMAKE_BINARY_SUBDIR:=openwrt-build

CMAKE_OPTIONS += \
	-DLV_CONF_INCLUDE_SIMPLE=TRUE \
	-DLV_DEFCONFIG_PATH=$(TOPDIR)/.config \
	-DBUILD_SHARED_LIBS=FALSE \
	-DLV_CONF_BUILD_DISABLE_EXAMPLES=ON \
	-DLV_CONF_BUILD_DISABLE_DEMOS=ON

define Package/lvgl
  SECTION:=libs
  CATEGORY:=Libraries
  TITLE:=Light and Versatile Graphics Library
  URL:=https://lvgl.io/
  DEPENDS:=+libstdcpp
endef

define Package/lvgl/description
 Embedded graphics library to create beautiful
 UIs for any MCU, MPU and display type.
endef

define Build/Prepare
	$(call Build/Prepare/Default)
	$(CP) -r lv_conf.h $(PKG_BUILD_DIR)/
endef

$(eval $(call BuildPackage,lvgl))
