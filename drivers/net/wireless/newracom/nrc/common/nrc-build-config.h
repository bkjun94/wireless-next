/* SPDX-License-Identifier: BSD-3-Clause-Clear */
/*
 * Copyright (c) 2016-2024 Newracom, Inc.
 *
 * Build configuration shared by all layers: kernel version compatibility.
 * Kconfig options are the CONFIG_NRC7394_* symbols.
 */

#ifndef _NRC_BUILD_CONFIG_H_
#define _NRC_BUILD_CONFIG_H_

#include <linux/version.h>
#include <linux/timer.h>

#if KERNEL_VERSION(6, 0, 0) <= LINUX_VERSION_CODE
/*
 * Kernel 6.0+ API changes
 * refer https://lore.kernel.org/all/20220713114425.fa593e78de9a.I67a99fcbfcac0cefb4dcbb85e8b7d719b16d8a7c@changeid/
 */
#define NRC_USE_VIF_CFG
#define NRC_USE_LINK_ID
#endif

#if KERNEL_VERSION(5, 19, 2) <= LINUX_VERSION_CODE
#define NRC_USE_BSS_CHAN_CONF
#endif

#if KERNEL_VERSION(6, 17, 0) <= LINUX_VERSION_CODE
/*
 * Kernel 6.17+ API changes: ieee80211_ops config(), set_rts_threshold() and
 * set_frag_threshold() take an additional radio_idx argument.
 */
#define NRC_USE_RADIO_IDX
#endif

#if KERNEL_VERSION(5, 19, 0) <= LINUX_VERSION_CODE
#define NRC_SUPPORT_LINK_STA
#endif

#if KERNEL_VERSION(6, 2, 0) <= LINUX_VERSION_CODE
#define NRC_SUPPORT_AMPDU_TX_DELAY_ADDBA
#endif

#if KERNEL_VERSION(5, 16, 0) <= LINUX_VERSION_CODE
/*
 * 5.16 removed spi_busnum_to_master(): from 5.16 the SPI device comes from
 * the DT; older kernels let the driver create it with spi_new_device().
 */
#define NRC_SPI_USE_DT
#endif

#if KERNEL_VERSION(6, 2, 0) <= LINUX_VERSION_CODE
#define NRC_SUPPORT_SPLIT_OPS_NETLINK
#endif

#if KERNEL_VERSION(6, 15, 0) <= LINUX_VERSION_CODE
/*
 * Kernel API compatibility for the supported kernels (5.10 and later).
 *
 * The legacy timer helpers were renamed upstream and the old names removed:
 *   6.15: del_timer() / del_timer_sync() -> timer_delete() / timer_delete_sync()
 *   6.16: try_to_del_timer_sync()        -> timer_delete_sync_try()
 *   6.16: from_timer()                   -> timer_container_of()
 * The macros map the old spelling onto the new one; every definition is
 * guarded so a kernel that still provides the old name is left untouched.
 */
#ifndef del_timer
#define del_timer(t)			timer_delete(t)
#endif
#ifndef del_timer_sync
#define del_timer_sync(t)		timer_delete_sync(t)
#endif
#endif /* >= 6.15 */

#if KERNEL_VERSION(6, 16, 0) <= LINUX_VERSION_CODE
#ifndef try_to_del_timer_sync
#define try_to_del_timer_sync(t)	timer_delete_sync_try(t)
#endif
#ifndef from_timer
#define from_timer(var, callback_timer, timer_fieldname) \
	timer_container_of(var, callback_timer, timer_fieldname)
#endif
#endif /* >= 6.16 */

#endif
