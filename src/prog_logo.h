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

#ifndef PS2READBENCHMARK_LOGO_H
#define PS2READBENCHMARK_LOGO_H

#include <gsKit.h>
#include <stdint.h>
#include <math.h>
#include <malloc.h>
#include <time.h>
#include <stdlib.h>
#include <kernel.h>
void PS2ReadBenchmarkLogo_InitAnimation(GSGLOBAL *gsGlobal, int x, int y);

void PS2ReadBenchmarkLogo_Animate(GSGLOBAL *gsGlobal, int x, int y, int amp);
void PS2ReadBenchmarkOrb_Init(GSGLOBAL *gsGlobal);
void PS2ReadBenchmarkOrb_Clear(bool val);
void PS2ReadBenchmarkOrb_Reset();
void clearOrbAnimation(GSGLOBAL *gsGlobal, int x_c, int y_c, int radius);
void PS2ReadBenchmarkOrb_Animate(GSGLOBAL *gsGlobal, int x, int y, int num_orbs);

#endif
