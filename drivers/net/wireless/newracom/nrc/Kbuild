# SPDX-License-Identifier: BSD-3-Clause-Clear
#
# Newracom NRC7394 802.11ah HaLow driver
#
# The driver is split into a SPI backend, a HAL core and one or more
# frontends. Every layer talks to the others only through the headers in
# common/, so that directory is the one include path shared by all of them.

# This directory as kbuild read this file: right from the object tree in a
# kernel build (with or without O=) and in an external build (M=), on every
# kernel version, whatever $(src) holds there
nrc_dir := $(dir $(lastword $(MAKEFILE_LIST)))

subdir-ccflags-y := -I$(nrc_dir)common

# Module layout (Kconfig NRC7394_LAYERS_*): three layers are built in their
# own directories, two or one by assembly/layers.mk from the same objects
ifneq ($(CONFIG_NRC7394_LAYERS_1)$(CONFIG_NRC7394_LAYERS_2),)
include $(nrc_dir)assembly/layers.mk
else
obj-$(CONFIG_NRC7394)		+= backend/nrc_spi/
obj-$(CONFIG_NRC7394)		+= hal/nrc_core/
obj-$(CONFIG_NRC7394)		+= frontend/nrc_wlan/
obj-$(CONFIG_NRC7394_MCP)	+= frontend/nrc_mcp/
endif
