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

#ifndef METRICS_H
#define METRICS_H

#include <tamtypes.h>

#define RPC_ID_IOPMONI 0x123
// Wichtig: Die Struct muss ein Vielfaches von 16 Bytes groß sein (Quadword-Alignment für DMA)
typedef struct {
		unsigned int proc_usage; // 4 Bytes
		unsigned int free_ram;	 // 4 Bytes
		unsigned int reserved1;	 // 4 Bytes
		unsigned int reserved2;	 // 4 Bytes (Padding für 16-Byte-Ausrichtung)
} __attribute__((aligned(16))) iop_metrics_t;

#endif