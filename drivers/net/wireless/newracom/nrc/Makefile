# SPDX-License-Identifier: BSD-3-Clause-Clear
#
# Newracom NRC7394 driver: build outside the kernel tree (make -C $(KDIR) M=).
# The build itself is the Kbuild files (Kbuild here, a Makefile in each layer
# directory); this file turns the make variables below into the Kconfig
# symbols those files and the sources read, and installs the result.
#

KDIR ?= /lib/modules/$(shell uname -r)/build

# Debug mode (default: n)
DEBUG ?= n

# IBSS (ad-hoc) mode, Kconfig NRC7394_IBSS (default: n)
IBSS ?= n

# TX power set by iw/iwconfig, Kconfig NRC7394_IW_TXPOWER (default: y)
IW_TXPOWER ?= y

# Vendor IEs from unassociated peers passed to user space, Kconfig
# NRC7394_VENDOR_IE_FROM_ANY_PEER (default: y)
VENDOR_IE_FROM_ANY_PEER ?= y

# WLAN extension nrc_wlan_ext.ko (private netlink interface), Kconfig
# NRC7394_WLAN_EXT (default: y)
WLAN_EXT ?= y

# Module layout (assembly/layers.mk): 3 = nrc_spi, nrc_core, nrc_wlan, nrc-mcp;
# 2 = nrc_spi (SPI backend + HAL core), nrc_wlan, nrc-mcp; 1 = nrc (every layer).
# The WLAN extension nrc_wlan_ext comes with WLAN_EXT=y as its own module in 3
# and 2, inside nrc in 1.
LAYERS ?= 3

# Auto-detect architecture for native builds
ifeq ($(ARCH),)
    UNAME_ARCH := $(shell uname -m)
    ifeq ($(UNAME_ARCH),x86_64)
        ARCH := x86_64
    else ifeq ($(UNAME_ARCH),aarch64)
        ARCH := arm64
    else ifeq ($(UNAME_ARCH),armv7l)
        ARCH := arm
    else
        ARCH := $(UNAME_ARCH)
    endif
endif

# Module directories
BACKEND_DIR = backend/nrc_spi
HAL_DIR = hal/nrc_core
WLAN_DIR = frontend/nrc_wlan
MCP_DIR = frontend/nrc_mcp
WLAN_EXT_DIR = $(WLAN_DIR)/ext
# CURDIR, not PWD, is this directory: PWD is inherited from the invoking
# shell, so `make -C <this dir>` (as an installer or CI does) would point
# M= at the caller's directory.

# Collected build outputs (all .ko files in one place)
ARTIFACTS_DIR ?= $(CURDIR)/artifacts
ifeq ($(LAYERS),3)
KO_FILES = $(BACKEND_DIR)/nrc_spi.ko $(HAL_DIR)/nrc_core.ko \
           $(WLAN_DIR)/nrc_wlan.ko $(MCP_DIR)/nrc-mcp.ko
ifeq ($(WLAN_EXT),y)
KO_FILES += $(WLAN_EXT_DIR)/nrc_wlan_ext.ko
endif
else ifeq ($(LAYERS),2)
KO_FILES = nrc_spi.ko nrc_wlan.ko nrc-mcp.ko
ifeq ($(WLAN_EXT),y)
KO_FILES += nrc_wlan_ext.ko
endif
else ifeq ($(LAYERS),1)
KO_FILES = nrc.ko
else
$(error LAYERS=$(LAYERS): use 3, 2 or 1)
endif

# Module install path (for modprobe support)
INSTALL_MOD_DIR ?= /lib/modules/$(shell uname -r)/extra/nrc
# Every module any layout builds: an install removes the other layouts' ones
ALL_KO_NAMES = nrc_spi.ko nrc_core.ko nrc_wlan.ko nrc_wlan_ext.ko nrc-mcp.ko nrc.ko

# Firmware
FIRMWARE_DIR    = firmware
FW_SRC          = $(FIRMWARE_DIR)/nrc7394_cspi.bin
FW_DST_NAME     = uni_s1g.bin
BD_SRC          = $(FIRMWARE_DIR)/nrc7394_bd.dat
LIB_FIRMWARE    = /lib/firmware

# The Kconfig symbols of this build (what a kernel .config would hold) and,
# from the same list, the ones the C sources test with IS_ENABLED(). Every
# symbol is given, an unset one empty: a value on the make command line
# replaces only that name in the kernel's auto.conf.
NRC_KCONFIG := CONFIG_NRC7394=m CONFIG_NRC7394_MCP=m
NRC_KCONFIG += $(foreach l,1 2 3,CONFIG_NRC7394_LAYERS_$(l)=$(if $(filter $(l),$(LAYERS)),y))
NRC_KCONFIG += CONFIG_NRC7394_DEBUG=$(if $(filter y,$(DEBUG)),y)
NRC_KCONFIG += CONFIG_NRC7394_IBSS=$(if $(filter y,$(IBSS)),y)
NRC_KCONFIG += CONFIG_NRC7394_IW_TXPOWER=$(if $(filter y,$(IW_TXPOWER)),y)
NRC_KCONFIG += CONFIG_NRC7394_WLAN_EXT=$(if $(filter y,$(WLAN_EXT)),m)
NRC_KCONFIG += CONFIG_NRC7394_VENDOR_IE_FROM_ANY_PEER=$(if $(filter y,$(VENDOR_IE_FROM_ANY_PEER)),y)
NRC_C_OPTIONS := DEBUG IBSS IW_TXPOWER WLAN_EXT VENDOR_IE_FROM_ANY_PEER
NRC_DEFINES := $(foreach c,$(filter-out %=,$(NRC_KCONFIG)),$(if $(filter $(addprefix CONFIG_NRC7394_,$(NRC_C_OPTIONS)),$(firstword $(subst =, ,$(c)))),-D$(firstword $(subst =, ,$(c)))=1))

# The C sources see the kernel's autoconf.h ahead of the -D above: an option
# a KDIR kernel configured for this driver turns on cannot be turned off here
NRC_KDIR_ON := $(shell sed -n 's/^\(CONFIG_NRC7394_[A-Z0-9_]*\)=[ym]$$/\1/p' $(KDIR)/include/config/auto.conf 2>/dev/null)
NRC_KDIR_CLASH := $(filter $(NRC_KDIR_ON),$(patsubst %=,%,$(filter $(addprefix CONFIG_NRC7394_,$(addsuffix =,$(NRC_C_OPTIONS))),$(NRC_KCONFIG))))

# Compiler flags of this build only: warnings are errors here, the options
# above, debug symbols with DEBUG=y; a KCFLAGS given to make comes first
NRC_KCFLAGS := $(strip $(KCFLAGS) -Wall -Werror $(NRC_DEFINES) $(if $(filter y,$(DEBUG)),-g))

# Branch protection for a kernel that asks for -msign-return-address=all (GCC 8
# builds, Raspberry Pi 5.10): GCC 10 and later reject that switch with a
# warning. Decided when kbuild compiles, from the kernel's own flags: drop the
# old switch and ask for the same protection the new way. Only a kernel whose
# flags carry the old switch is touched: a newer one asks for
# -mbranch-protection itself, and a flag added here would override it. A
# CFLAGS_MODULE given to make is kept, ahead of the added flag.
# The compiler kbuild will use: a CC given to make, else the cross gcc
NRC_CC := $(if $(filter command line environment,$(firstword $(origin CC))),$(CC),$(CROSS_COMPILE)gcc)
NRC_PAC_RET := $(shell LC_ALL=C $(NRC_CC) -mbranch-protection=pac-ret+leaf -c -x c /dev/null -o /dev/null >/dev/null 2>&1 && echo y)
NRC_OLD_SIGN := $(findstring no longer supported,$(shell LC_ALL=C $(NRC_CC) -msign-return-address=all -c -x c /dev/null -o /dev/null 2>&1))
NRC_BRANCH_PROT := $(if $(NRC_OLD_SIGN),'ccflags-remove-y=$$(filter -msign-return-address=all,$$(KBUILD_CFLAGS))' \
	$(if $(NRC_PAC_RET),'CFLAGS_MODULE=$(CFLAGS_MODULE) $$(if $$(filter -msign-return-address=all,$$(KBUILD_CFLAGS)),-mbranch-protection=pac-ret+leaf)'))

# kbuild in the kernel tree, for this directory (arguments: recipes write
# $(MAKE) itself, so make passes its job slots on)
NRC_KBUILD = -C $(KDIR) M=$(CURDIR) ARCH=$(ARCH) CROSS_COMPILE=$(CROSS_COMPILE)

.PHONY: all modules clean install uninstall firmware_install help checkstyle
.PHONY: backend hal wlan wlan_ext mcp collect ko-list

all: modules

# Every module of the layout in one kbuild run
modules:
	@$(if $(NRC_KDIR_CLASH),echo "Error: $(KDIR) configures $(NRC_KDIR_CLASH) for this driver;" \
		"build with those options on or use a kernel without them" >&2; exit 1)
	@echo "Building $(KO_FILES) (LAYERS=$(LAYERS))..."
	@$(MAKE) $(NRC_KBUILD) $(NRC_KCONFIG) KCFLAGS="$(NRC_KCFLAGS)" $(NRC_BRANCH_PROT) \
		KBUILD_MODPOST_WARN=$(KBUILD_MODPOST_WARN) modules
	@$(MAKE) --no-print-directory collect
	@echo "All modules built successfully!"

# Per-layer target names, kept for build images made with older scripts that
# still name them: the layers build together, so each builds the whole layout
backend hal wlan wlan_ext mcp: modules

# Copy every built .ko into ARTIFACTS_DIR so they are all in one place
collect:
	@mkdir -p $(ARTIFACTS_DIR)
	@for ko in $(ARTIFACTS_DIR)/*.ko; do \
		case " $(notdir $(KO_FILES)) " in *" $$(basename $$ko) "*) ;; *) rm -f "$$ko";; esac; \
	done
	@copied=""; \
	for ko in $(KO_FILES); do \
		if [ -f "$$ko" ]; then \
			cp -p "$$ko" $(ARTIFACTS_DIR)/; \
			copied="$$copied $$(basename $$ko)"; \
		fi; \
	done; \
	echo "Artifacts ($(ARTIFACTS_DIR)):$$copied"

# kbuild cleans the directories of the layout it is given: the three-layer
# one reaches every layer directory, the one-module one the top directory
clean:
	@$(MAKE) $(NRC_KBUILD) CONFIG_NRC7394=m CONFIG_NRC7394_MCP=m CONFIG_NRC7394_WLAN_EXT=m clean
	@$(MAKE) $(NRC_KBUILD) CONFIG_NRC7394=m CONFIG_NRC7394_LAYERS_1=y CONFIG_NRC7394_WLAN_EXT=m clean
	@rm -rf $(ARTIFACTS_DIR)
	@echo "Clean completed!"

# Per-layer clean names, kept for build images made with older scripts
clean-all clean-backend clean-hal clean-frontend clean-wlan clean-mcp: clean

# checkpatch on every source file of the driver, as for a kernel submission.
# --strict looks up kernel names in a full kernel source (--root); a
# headers-only KDIR has none, so the check stops there instead of running
# without them.
# a kernel source tree as checkpatch itself accepts it for --root
nrc_src_tree = $(shell $(1)/scripts/checkpatch.pl --root=$(1) --no-signoff -q - </dev/null >/dev/null 2>&1 && echo $(1))
NRC_CP_ROOT = $(firstword $(call nrc_src_tree,$(KDIR)) $(call nrc_src_tree,$(KDIR)/source))
checkstyle:
	@$(if $(NRC_CP_ROOT),,echo "Error: no kernel source tree in $(KDIR) (checkpatch --strict needs one);" \
		"run with KDIR=<kernel source tree>" >&2; exit 1)
	@echo "checkpatch: kernel source $(NRC_CP_ROOT)"
	@cd $(CURDIR) && $(NRC_CP_ROOT)/scripts/checkpatch.pl --strict --root=$(NRC_CP_ROOT) --terse -f \
		$$(find . -name '*.[ch]' -not -path './tests/*' -not -path './scripts/*' -not -path './docs/*'); \
		rc=$$?; rm -f .checkpatch-camelcase.*; exit $$rc

firmware_install:
	@echo "Installing firmware to $(LIB_FIRMWARE)..."
	@if [ ! -f "$(FW_SRC)" ]; then \
		echo "Error: $(FW_SRC) not found"; exit 1; \
	fi
	@if [ ! -f "$(BD_SRC)" ]; then \
		echo "Error: $(BD_SRC) not found"; exit 1; \
	fi
	@sudo install -m 0644 $(FW_SRC) $(LIB_FIRMWARE)/$(FW_DST_NAME)
	@sudo install -m 0644 $(BD_SRC) $(LIB_FIRMWARE)/
	@echo "  $(FW_SRC) -> $(LIB_FIRMWARE)/$(FW_DST_NAME)"
	@echo "  $(BD_SRC) -> $(LIB_FIRMWARE)/$(notdir $(BD_SRC))"
	@echo "Firmware installed!"

install: modules firmware_install modules_install
	@echo "Running depmod..."
	@sudo depmod -a
	@echo "Install completed! Use 'modprobe nrc_spi / nrc_core / nrc_wlan / nrc_wlan_ext / nrc-mcp' to load."

uninstall:
	@echo "Removing installed modules..."
	@sudo rm -f $(addprefix $(INSTALL_MOD_DIR)/,$(ALL_KO_NAMES))
	@echo "Removing installed firmware..."
	@sudo rm -f $(LIB_FIRMWARE)/$(FW_DST_NAME)
	@sudo rm -f $(LIB_FIRMWARE)/$(notdir $(BD_SRC))
	@echo "Running depmod..."
	@sudo depmod -a
	@echo "Uninstall completed!"

modules_install:
	@echo "Installing kernel modules to $(INSTALL_MOD_DIR)..."
	@sudo install -d $(INSTALL_MOD_DIR)
	@sudo rm -f $(addprefix $(INSTALL_MOD_DIR)/,$(filter-out $(notdir $(KO_FILES)),$(ALL_KO_NAMES)))
	@for ko in $(KO_FILES); do \
		if [ -f "$$ko" ]; then \
			sudo install -m 0644 $$ko $(INSTALL_MOD_DIR)/; \
			echo "  $$ko -> $(INSTALL_MOD_DIR)/"; \
		fi; \
	done
	@echo "Kernel modules installed!"

# The .ko files of this LAYERS build (paths in the tree), for build scripts
ko-list:
	@echo $(KO_FILES)

help:
	@echo "NRC7394 Modular Driver Build System"
	@echo ""
	@echo "Targets:"
	@echo "  all/modules  - Build every module of the layout (LAYERS)"
	@echo "  clean        - Clean all modules"
	@echo "  checkstyle   - checkpatch --strict report on every driver source file"
	@echo "  install          - Build + install modules & firmware to system (requires sudo)"
	@echo "  firmware_install - Install firmware files to $(LIB_FIRMWARE) only"
	@echo "  modules_install  - Install .ko files to $(INSTALL_MOD_DIR) + firmware"
	@echo "  uninstall        - Remove installed modules & firmware from system"
	@echo ""
	@echo "Options:"
	@echo "  DEBUG=y      - Enable debug messages and symbols"
	@echo "  IBSS=y       - Enable IBSS (ad-hoc) mode (firmware needs IBSS too)"
	@echo "  IW_TXPOWER=n - Ignore iw/iwconfig TX power (board data only)"
	@echo "  WLAN_EXT=n   - No nrc_wlan_ext.ko (private netlink interface)"
	@echo "  VENDOR_IE_FROM_ANY_PEER=n - Pass vendor IEs only from the associated peer"
	@echo "  LAYERS=2     - nrc_spi.ko (SPI backend + HAL core), nrc_wlan.ko, nrc_wlan_ext.ko, nrc-mcp.ko"
	@echo "  LAYERS=1     - nrc.ko (every layer)"
	@echo ""
	@echo "Cross-compilation:"
	@echo "  make KDIR=/path/to/kernel ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu-"
	@echo ""
	@echo "Examples:"
	@echo "  make                    - Build release version"
	@echo "  make DEBUG=y            - Build debug version"
	@echo "  make clean && make      - Clean rebuild"
