include $(TOPDIR)/rules.mk

PKG_NAME:=libubox_mqtt
PKG_RELEASE:=1

PKG_INSTALL:=1
PKG_BUILD_FLAGS:=lto

include $(INCLUDE_DIR)/package.mk
include $(INCLUDE_DIR)/cmake.mk

CMAKE_OPTIONS+= \
	-DBUILD_EXAMPLES=OFF \
	-DBUILD_TESTING=OFF

define Package/libubox_mqtt
  TITLE:=MQTT integration for libubox's uloop.
  CATEGORY:=SMARTRG
  SECTION:=utils
  DEPENDS:=+libubox +libmosquitto
endef

define Package/$(PKG_NAME)/description
	A C library that integrates MQTT messaging with OpenWrt's uloop event system, providing a ubus-like interface for MQTT communication.
endef


define Build/InstallDev
	$(INSTALL_DIR) $(1)/usr/include/libubox_mqtt
	$(CP) $(PKG_BUILD_DIR)/mqtt.h  $(1)/usr/include/libubox_mqtt
	$(CP) $(PKG_BUILD_DIR)/topic.h  $(1)/usr/include/libubox_mqtt

	$(INSTALL_DIR) $(1)/usr/lib
	$(CP) $(PKG_INSTALL_DIR)/usr/lib/libubox_mqtt.a  $(1)/usr/lib/
	$(CP) $(PKG_INSTALL_DIR)/usr/lib/libubox_mqtt.so*  $(1)/usr/lib/
endef

define Package/$(PKG_NAME)/install
	$(INSTALL_DIR) $(1)/usr/lib
	$(CP) $(PKG_INSTALL_DIR)/usr/lib/libubox_mqtt.so*  $(1)/usr/lib/
endef

$(eval $(call BuildPackage,$(PKG_NAME)))
