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
 

#include <stdio.h>
#include <malloc.h> 
#include <dmaKit.h>
#include <kernel.h>
#include <stdint.h>
#include <math.h>

#include "common.h"



#define RGBA(r, g, b, a) ((u64)(r) | ((u64)(g) << 8) | ((u64)(b) << 16) | ((u64)(a) << 24))

#define COLOR_SHADOW RGBA(0, 0, 12, 0x00)
#define COLOR_MAIN RGBA(60, 165, 255, 0x80)
#define COLOR_LIGHT RGBA(130, 225, 255, 0x80)
#define COLOR_DEBUG RGBA(130, 225, 255, 0x80)
#define COLOR_GREY RGBA(55, 55, 55, 0x80)
#define COLOR_SEEK RGBA(0, 0xee, 0, 0x80)
#define COLOR_BLACK_OPAQUE RGBA(0, 0, 0, 0x80)
#define COLOR_WHITE_OPAQUE RGBA(255, 255, 255, 0x50)


#define PLOT_X 360
#define PLOT_Y 64
#define PLOT_W 270
#define PLOT_H 160


#define OVERVIEW_X 360
#define OVERVIEW_Y 240
#define OVERVIEW_W 270
#define OVERVIEW_H 160

#define MAIN_MENU_X 20
#define MAIN_MENU_Y (37 * 9)


#if DEBUG
#define DEBUG_INDIC_1 ">"
#define DEBUG_INDIC_2 ")"
#define DEBUG_LOG(str, ...) debug_logf(1, DEBUG_INDIC_1 str, ##__VA_ARGS__)
#define DEBUG_LOG2(str, ...) debug_logf(2, DEBUG_INDIC_2 str, ##__VA_ARGS__)
#else
#define DEBUG_LOG(...) ((void)0)
#define DEBUG_LOG2(...) ((void)0)
#endif



void scr_putString(int x, int y, char *str);

void scr_putStringColor(int x, int y, char *str, u32 color);

void scr_clearString(int x, int y, char *str);
void scr_clearCols(int x, int y, int l);

void log_redraw(void);

void scr_logf(const char *format, ...);
void debug_logf(int level, const char *format, ...);
void gs_draw_box(GSGLOBAL *gsGlobal, int x1, int y1, int x2, int y2, u32 color);


void gs_draw_box(GSGLOBAL *gsGlobal, int x1, int y1, int x2, int y2, u32 color);
void gs_clear_box(GSGLOBAL *gsGlobal, int x1, int y1, int x2, int y2);
void clearMenu();
void draw_block_gradient(GSGLOBAL *gsGlobal, float x1, float x2, float y_bottom, float y_top);
void plotResult(GSGLOBAL *gsGlobal, const benchResult_t *result);
void renderResultOverview(GSGLOBAL *gsGlobal, const benchResult_t *result, int num);


typedef enum {
		BTN_CROSS,
		BTN_CIRCLE,
		BTN_TRIANGLE,
		BTN_SQUARE,
		BTN_DPAD,
		BTN_START,
		BTN_SELECT,
		BTN_L1,
		BTN_L2,
		BTN_R1,
		BTN_R2
} PS2ButtonID;

void animate_bar(GSGLOBAL *gsGlobal, int x, int y, int w, int h, u32 color);
void resetButtons();
void drawButtonAndLabel(int button_id, char *label);
void init_tex(GSTEXTURE *tex);
void generate_textures(GSGLOBAL *gsGlobal);
void drawButtonTexture(GSGLOBAL *gsGlobal, int x, int y, int button_id);

 