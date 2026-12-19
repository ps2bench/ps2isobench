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
/*
 * Adapted Code from
 * 	ps2homebrew/OSD-Initialization-Libraries
 *      Licenced under GPL-3.0
 *  	Adapted functions: ReadModelName, sceCdRM
 *		
*/

#ifndef READMODEL_H
#define READMODEL_H

#include <kernel.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include <fcntl.h>
#include <unistd.h>
#include <dirent.h>
#include <malloc.h>
#include <stddef.h>
#include <debug.h>
#include <math.h>

#include <tamtypes.h>
#include <libcdvd.h>

#define MODEL_NAME_MAX_LEN 17

int sceCdRM_CUSTOM(char *ModelName, unsigned int *stat);
int sceCdRM(char *ModelName, unsigned int *stat);

int ReadModelName_CUSTOM(char *ConsoleROMVER, char *name);
int ReadModelName(char *ConsoleROMVER, char *name);
int ReadConsoleInfo(char *romver, char *buffer, size_t dst_size);

#endif