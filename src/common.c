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

#include "common.h"

GSGLOBAL *gsGlobal; 
char guessStorage[16];



#define UNIT_SI 1

#if UNIT_SI

	char *kbunit = "KB";
	unsigned int multipl = 1000;
#else
	char *kbunit = "KiB";
	unsigned int multipl = 1024;
#endif


#if DEBUG
	unsigned int debugLevel = 1;
#else
	unsigned int debugLevel = 0;
#endif

char log_lines[LOG_LINES][LOG_COLS + 1];
int log_count = 0;
int log_cursor = 0;

int rmode = MODE_FILEIO;

int datafile = 0;
char modelName[17] __attribute__((aligned(64)));

char *modeLabel[3] = {"FileIO (newlib)", "Streaming (cdvd)", "Standard (cdvd)"}; 





char *dataLabel[NUM_DATA] = {"Random", "Zero", "FMV", "Sound", "Textures RGB32", "Textures 256"};

char *dataPath[NUM_DATA] = {"\\DATA\\RDATA.DAT;1", "\\DATA\\ZDATA.DAT;1",  "\\DATA\\FMV.DAT;1",
							"\\DATA\\SND.DAT;1",   "\\DATA\\TX_RGB.DAT;1", "\\DATA\\TX_256.DAT;1"};




double max(double a, double b)
{
		return (a > b) ? a : b;
}

void sleep_ms(unsigned int milliseconds)
{
		struct timespec request;

		request.tv_sec = milliseconds / 1000;
		request.tv_nsec = (milliseconds % 1000) * 1000000L;

		nanosleep(&request, 0);
}
