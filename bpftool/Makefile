#
# Copyright (C) 2020-2024 OpenWrt.org
#
# This is free software, licensed under the GNU General Public License v2.
# See /LICENSE for more information.
#

include $(TOPDIR)/rules.mk

PKG_NAME:=bpftool
PKG_VERSION:=7.6.0
PKG_RELEASE:=1

PKG_SOURCE:=$(PKG_NAME)-$(PKG_VERSION).tar.gz
PKG_SOURCE_URL:=https://github.com/libbpf/bpftool/archive/refs/tags/v$(PKG_VERSION).tar.gz?
PKG_HASH:=skip

PKG_MAINTAINER:=Your Name <your.email@example.com>
PKG_LICENSE:=GPL-2.0-only OR BSD-2-Clause
PKG_LICENSE_FILES:=LICENSE

HOST_BUILD_PARALLEL:=1

include $(INCLUDE_DIR)/package.mk
include $(INCLUDE_DIR)/host-build.mk

define Package/bpftool
  SECTION:=net
  CATEGORY:=Network
  TITLE:=bpftool - eBPF inspection and manipulation tool
  URL:=https://github.com/libbpf/bpftool
  DEPENDS:=+libc +libelf +zlib
endef

define Package/bpftool/description
  bpftool is a tool for inspection and simple manipulation of eBPF programs
  and maps. It allows for inspection of kernel-loaded eBPF programs and maps,
  manipulation of maps, and loading/unloading/attaching eBPF programs.
endef

HOST_MAKE_FLAGS += \
	EXTRA_CFLAGS="$(HOST_CFLAGS) $(HOST_CPPFLAGS)" \
	EXTRA_LDFLAGS="$(HOST_LDFLAGS)" \
	CC="$(HOSTCC)" \
	LD="ld" \
	OUTPUT="$(HOST_BUILD_DIR)/" \
	prefix="$(HOST_BUILD_PREFIX)" \
	V=1

HOST_MAKE_PATH:=src

define Host/Configure
	# Initialize libbpf submodule if needed
	if [ -d $(HOST_BUILD_DIR)/.git ]; then \
		cd $(HOST_BUILD_DIR) && \
		git submodule update --init || true; \
	fi
endef

define Host/Install
	$(INSTALL_DIR) $(HOST_BUILD_PREFIX)/sbin
	$(INSTALL_BIN) $(HOST_BUILD_DIR)/bpftool $(HOST_BUILD_PREFIX)/sbin/
endef

$(eval $(call HostBuild))
