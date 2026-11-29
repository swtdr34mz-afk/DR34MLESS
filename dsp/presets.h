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
extern const int DD_NPRESETS;
void dd_preset_values(int i, float *v);   /* all DD_NPARAM values of patch i (INIT's for what it does not set) */

#ifdef __cplusplus
}
#endif
