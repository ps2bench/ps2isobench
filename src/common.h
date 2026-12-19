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


#ifndef COMMON_H
#define COMMON_H

#include <time.h>

#include <iopcontrol.h>
#include <sifrpc.h>

#include <sifcmd.h>



#include <gsKit.h>
#include <gsToolkit.h> 
#include <osd_config.h>
#include <debug.h>


// DEBUG BUILD FLAG TO DISPLAY DEBUG MESSAGES IN SCREEN LOG

#ifndef DEBUG
#define DEBUG 1
#endif






extern GSGLOBAL *gsGlobal;   
extern char * kbunit;
extern unsigned int multipl;   

extern char guessStorage[16];
   

double max(double a, double b);     
void sleep_ms(unsigned int  ms);      

#define LOG_Y_POS 72
#define LOG_X_POS 10

// Log definitions
#define LOG_LINES 2048 // Buffer length
#define LOG_COLS 64
#define LOG_COLS_VISIBLE 42
#define LOG_LINES_VISIBLE 28


extern unsigned int debugLevel;


extern char log_lines[LOG_LINES][LOG_COLS + 1];
extern int log_count ;
extern int log_cursor;

extern int rmode;

extern int datafile;
extern char modelName[17] __attribute__((aligned(64)));

extern char *modeLabel[3]; 

#define NUM_DATA 6



extern char *dataLabel[NUM_DATA];

extern char *dataPath[NUM_DATA];

typedef struct {
		double avg_speed_kbps;
		double avg_seektime_ms;
		double max_speed_kbps;
		double max_seektime_ms;
		double seektimes[31];
		double blockspeeds[31];
		double elapsed_time_s;
		int num_cycles;
		int blocksize;
		bool random;
		int totalBytesRead;
		bool error;
} benchResult_t;


typedef enum {MODE_FILEIO, MODE_CDVD_STREAMING, MODE_CDVD_NONSTR} MODE_ID;


#endif