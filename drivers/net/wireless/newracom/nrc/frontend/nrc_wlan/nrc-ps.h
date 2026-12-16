/* SPDX-License-Identifier: BSD-3-Clause-Clear */
/*
 * Copyright(c) 2016-2024 Newracom, Inc.
 */

#ifndef _NRC_PS_H_
#define _NRC_PS_H_

#include "nrc.h"
#include "nrc-ps-common.h"

/* Note: enum NRC_PS_REASON is now defined in nrc-ps-common.h
 * to allow all layers (Backend, HAL, Frontend) to access it */

int nrc_ps_set_mode(struct nrc *nw, enum NRC_PS_MODE mode, u64 timeout,
		    struct cfg80211_wowlan *wowlan,
		    enum NRC_PS_REASON reason);

/*
 * Idle time (ms) before power save, for deep sleep and modem sleep. It is
 * set at build time: 6.0+ kernels never hand the user's power timeout
 * (iwconfig power timeout) to the driver, so this is the idle time there.
 * Before 6.0 the user's timeout wins and this replaces only mac80211's
 * 100 ms default (nrc_mac_ps_idle_ms).
 */
#define NRC_PS_DEFAULT_TIMEOUT_MS	3000

/* Dynamic PS functions: active when the hw announced SUPPORTS_DYNAMIC_PS */
static inline bool nrc_ps_dyn_enabled(struct nrc *nw)
{
	return ieee80211_hw_check(nw->hw, SUPPORTS_DYNAMIC_PS);
}

void nrc_ps_dyn_init(struct nrc *nw);
void nrc_ps_bcn_mon_restart(struct nrc *nw);
void nrc_ps_dyn_deinit(struct nrc *nw);
void nrc_ps_dyn_start(struct nrc *nw, int busy_delay_ms,
		      enum NRC_PS_REASON reason);/* Start PS timer with a busy-guard delay (ms) to defer sleep entry.
 * Pass 0 for a normal base-timeout start. */
void nrc_ps_dyn_stop(struct nrc *nw, enum NRC_PS_REASON reason);
void nrc_ps_wake_for_cmd(struct nrc *nw, int timeout_ms,
			 enum NRC_PS_REASON reason);
void nrc_ps_cmd_done(struct nrc *nw, enum NRC_PS_REASON reason);
void nrc_ps_dyn_now(struct nrc *nw);
void nrc_ps_twt_update(struct nrc *nw);

int nrc_ps_set_idle_mode(struct nrc *nw, char *msg);
int nrc_ps_set_idle_mode_delay(struct nrc *nw, char *msg, int delay_ms);
void nrc_ps_set_idle_mode_work_handler(struct work_struct *work);

#endif
