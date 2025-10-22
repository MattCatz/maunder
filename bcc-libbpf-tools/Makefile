#
# Copyright (C) 2024 OpenWrt.org
#
# This is free software, licensed under the GNU General Public License v2.
# See /LICENSE for more information.
#

# Packaging inspired by the `coreutils` package

include $(TOPDIR)/rules.mk

PKG_NAME:=bcc-libbpf-tools
PKG_VERSION:=0.35.0
PKG_RELEASE:=1

PKG_SOURCE:=bcc-$(PKG_VERSION).tar.gz
# https://github.com/iovisor/bcc/archive/refs/tags/v0.35.0.zip
# https://codeload.github.com/amrhassan/json4lua/tar.gz/$(PKG_VERSION)?
# PKG_SOURCE_URL:=https://codeload.github.com/iovisor/bcc/tar.gz/v$(PKG_VERSION)?
PKG_SOURCE_URL:=https://github.com/iovisor/bcc/releases/download/v$(PKG_VERSION)/bcc-src-with-submodule.tar.gz?
PKG_HASH:=a77c8dda4d0c0d93b5cad7b9c8539a7a180005b49ecfb0fbc3d902b5adb03ca2
PKG_BUILD_DIR:=$(BUILD_DIR)/bcc

PKG_MAINTAINER:=Matthew Cather <mattbob4@gmail.com>

PKG_BUILD_PARALLEL:=1

PKG_BUILD_DEPENDS := bpftool/host llvm-bpf/host bpf-headers !USE_GLIBC:argp-standalone bcc-libbpf-tools

include $(INCLUDE_DIR)/package.mk
include $(INCLUDE_DIR)/bpf.mk

# Base package - provides common build infrastructure
define Package/bcc-libbpf-tools
  SECTION:=utils
  CATEGORY:=Utilities
  SUBMENU:=BCC libbpf-tools
  TITLE:=BCC's CO-RE libbpf-tools (base package)
  URL:=https://github.com/iovisor/bcc
  DEPENDS:=libbpf libelf zlib
  BUILDONLY:=1
endef

define Package/bcc-libbpf-tools/description
  Base package for BCC CO-RE (Compile Once - Run Everywhere) BPF tools.
  This package provides the build infrastructure. Select individual tools below.
endef

BCC_TOOLS := bashreadline bindsnoop biolatency biopattern biosnoop biostacks biotop \
	bitesize cachestat capable cpudist cpufreq drsnoop execsnoop exitsnoop \
	filelife filetop fsdist fsslower funclatency gethostlatency hardirqs javagc \
	klockstat ksnoop llcstat mdflush mountsnoop numamove offcputime oomkill profile \
	readahead runqlat runqlen runqslower sigsnoop slabratetop softirqs solisten \
	statsnoop syncsnoop syscount tcptracer tcpconnect tcpconnlat tcplife tcppktlat \
	tcprtt tcpstates tcpsynbl tcptop vfsstat wakeuptime futexctn memleak opensnoop

# $(1) = Package name
# $(2) = Tool name
define ToolPackage
  define Package/$(1)
    SECTION:=utils
    CATEGORY:=Utilities
    SUBMENU:=BCC libbpf-tools
    TITLE:=$(2) utility from BCC's libbpf-tools
    URL:=https://github.com/iovisor/bcc
    DEPENDS:=+libbpf +libelf +zlib
  endef

  define Package/$(1)/description
    $(2) utility from BCC's libbpf-tools.
  endef
endef

$(foreach tool,$(BCC_TOOLS),$(eval $(call ToolPackage,bcc-libbpf-tools-$(tool),$(tool))))

BCC_ARCH := $(shell echo $(ARCH) | sed 's/x86_64/x86/' | sed 's/aarch64/arm64/' \
			 | sed 's/ppc64le/powerpc/' | sed 's/mips.*/mips/' \
			 | sed 's/riscv64/riscv/' | sed 's/loongarch.*/loongarch/' \
			 | sed 's/s390x/s390/')

ifneq ($(CONFIG_LIBC_USE_GLIBC),y)
	ARGP:=-largp
endif

define Build/Compile
	$(MAKE) -C $(PKG_BUILD_DIR)/libbpf-tools \
		CROSS_COMPILE="$(TARGET_CROSS)" \
		CC="$(TARGET_CC)" \
		CFLAGS="$(TARGET_CFLAGS) $(TARGET_CPPFLAGS) $(ARGP)" \
		LDFLAGS="$(TARGET_LDFLAGS) $(ARGP)" \
		ARCH="$(BCC_ARCH)" \
		CLANG="$(CLANG)" \
		LLVM_STRIP=$(LLVM_STRIP) \
		BPFCFLAGS="-g -O2 -Wall -isystem $(STAGING_DIR)/bpf-headers/user_headers/include -I $(STAGING_DIR)/bpf-headers/tools/lib" \
		BPFTOOL="$(STAGING_DIR_HOST)/bin/bpftool"
endef

define BuildTool
  define Package/$(1)/install
	$(INSTALL_DIR) $$(1)/usr/bin
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/libbpf-tools/$(2) $$(1)/usr/bin/$(2)
  endef

  $$(eval $$(call BuildPackage,$(1)))
endef

# Build base package
$(eval $(call BuildPackage,bcc-libbpf-tools))

# Build all tool packages
$(foreach tool,$(BCC_TOOLS),$(eval $(call BuildTool,bcc-libbpf-tools-$(tool),$(tool))))
