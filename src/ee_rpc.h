/*
 * PS2 ISO Benchmark — PS2 application to benchmark ISO and disc drive read speeds
 * Copyright (c) 2026 HakuPS2
 *
 *
 * SPDX-License-Identifier: AFL-3.0
 * Licensed under the Academic Free License version 3.0
 * Review LICENSE file for further details.
 *
 */

#include "iopmoni_irx/iop_metrics.h"

extern iop_metrics_t cached_metrics;
extern bool iopMonitorLoaded;

int load_irx(const char *path);
void update_iop_metrics(int mode);
int load_iop_IOPMONI();