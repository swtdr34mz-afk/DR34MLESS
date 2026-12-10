/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DR34MLESS) */
/* The factory patches (made by tools/make_presets.py). */
#pragma once
#include "dd.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct { const char *name, *category; } dd_preset_t;
extern const dd_preset_t DD_PRESETS[];
extern const int DD_NPRESETS;                 /* INIT PATCH + three SIGNATURE sounds */
extern const dd_preset_t DD_LEGACY[];                /* the old bank (Legacy folder, MPC, tests) */
extern const int DD_NLEGACY;
void dd_legacy_values(int i, float *v);
extern const int DD_PRESET_INIT;          /* INIT (after the SIGNATURE patches; a new instance opens with patch 0) */
#define DD_PRESETS_OLD_SHIFT 10           /* (sessions saved before 2.0: their patch numbers + this) */
void dd_preset_values(int i, float *v);   /* all DD_NPARAM values of patch i (INIT's for what it does not set) */

#ifdef __cplusplus
}
#endif
