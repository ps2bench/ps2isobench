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


#include "ui_graphic.h"



void scr_putString(int x, int y, char *str)
{
		u32 color = 0xffffff;
		int l = strlen(str);
		for (int i = 0; i < l; i++) {
				scr_putchar(x + 8 * i, y, color, str[i]);
		}
}

void scr_putStringColor(int x, int y, char *str, u32 color)
{
		int l = strlen(str);
		for (int i = 0; i < l; i++) {
				scr_putchar(x + 8 * i, y, color, str[i]);
		}
}

void scr_clearString(int x, int y, char *str)
{
		int l = strlen(str);
		for (int i = 0; i < l; i++) {
				scr_putchar(x + 8 * i, y, 0xffffff, ' ');
		}
}

void scr_clearCols(int x, int y, int l)
{
		for (int i = 0; i < l; i++) {
				scr_putchar(x + 8 * i, y, 0xffffff, ' ');
		}
}


void log_redraw(void)
{
		int i;

		int start = log_count - LOG_LINES_VISIBLE; // current cursor at bottom of log
		if (start < 0)
				start = 0;

		if (log_cursor >= 0 && log_cursor <= start) // custom log_cursor
				start = log_cursor;

		int end = log_count - start;

		if (end > LOG_LINES_VISIBLE)
				end = LOG_LINES_VISIBLE;

		// clear log
		gsKit_prim_sprite(gsGlobal, LOG_X_POS, LOG_Y_POS, LOG_X_POS + 8 * LOG_COLS_VISIBLE,
						  LOG_Y_POS + LOG_LINES_VISIBLE * 9, 1, RGBA(0, 0, 0, 0x80));
		gsKit_vsync_wait();
		gsKit_queue_exec(gsGlobal);

		for (i = 0; i < end; i++) {

				switch (log_lines[i + start][0]) {
				case '*':
						scr_putStringColor(LOG_X_POS, LOG_Y_POS + i * 9, log_lines[i + start],
										   COLOR_MAIN);
						break;
				case '>':
				case ')':
						scr_putStringColor(LOG_X_POS, LOG_Y_POS + i * 9, log_lines[i + start],
										   COLOR_DEBUG);
						break;
				default:
						scr_putString(LOG_X_POS, LOG_Y_POS + i * 9, log_lines[i + start]);
				}
		}
}



static void scr_vlogf(const char *format, va_list opt)
{
		char text[LOG_COLS];
		vsnprintf(text, sizeof text, format, opt);

		if (log_count < LOG_LINES) {
				log_count++;
				strncpy(log_lines[log_count - 1], text, LOG_COLS);
				log_lines[log_count - 1][LOG_COLS - 2] = '\0';

				// backup and trim
				log_lines[log_count - 1][LOG_COLS - 1] = log_lines[log_count - 1][LOG_COLS_VISIBLE];
				log_lines[log_count - 1][LOG_COLS_VISIBLE - 1] = '\0';

		} else {
				strncpy(log_lines[log_count - 2], "* Warning: Log buffer full!\0",
						LOG_COLS_VISIBLE);
				strncpy(log_lines[log_count - 1], "* Please save log and reset!\0",
						LOG_COLS_VISIBLE);
		}

		// reset log cursor to go to bottom part of log
		log_cursor = log_count - LOG_LINES_VISIBLE;

		sleep_ms(15);
		log_redraw();
}

void scr_logf(const char *format, ...)
{

		va_list opt;

		va_start(opt, format);
		scr_vlogf(format, opt);
		va_end(opt);
}

 

void debug_logf(int level, const char *format, ...)
{

		if (level > debugLevel)
				return;

		va_list opt;
		va_start(opt, format);
		scr_vlogf(format, opt);
		va_end(opt);
}


void gs_draw_box(GSGLOBAL *gsGlobal, int x1, int y1, int x2, int y2, u32 color)
{

		gsKit_mode_switch(gsGlobal, GS_ONESHOT);
		gsKit_queue_reset(gsGlobal->Per_Queue);

		gsKit_prim_sprite(gsGlobal, x1, y1, x2, y2, 1, COLOR_BLACK_OPAQUE);

		gsKit_prim_line(gsGlobal, x1, y1, x2, y1, 2, color);

		gsKit_prim_line(gsGlobal, x1, y1, x1, y2, 2, color);
		gsKit_prim_line(gsGlobal, x2, y1, x2, y2, 2, COLOR_GREY);
		gsKit_prim_line(gsGlobal, x1, y2, x2, y2, 2, COLOR_GREY);

		gsKit_vsync_wait();
		gsKit_queue_exec(gsGlobal);
}

void gs_clear_box(GSGLOBAL *gsGlobal, int x1, int y1, int x2, int y2)
{

		u32 color = RGBA(0, 0, 0, 0x80); // black opaque alpha=0x80
		gsKit_mode_switch(gsGlobal, GS_ONESHOT);
		gsKit_queue_reset(gsGlobal->Per_Queue);
		gsKit_queue_reset(gsGlobal->Os_Queue);

		gsKit_prim_sprite(gsGlobal, x1, y1, x2, y2, 1, color);

		gsKit_vsync_wait();
		gsKit_queue_exec(gsGlobal);
}
 
void clearMenu()
{
		gs_clear_box(gsGlobal, MAIN_MENU_X, MAIN_MENU_Y, MAIN_MENU_X + (LOG_COLS_VISIBLE * 8),
					 MAIN_MENU_Y + 75);
}


void draw_block_gradient(GSGLOBAL *gsGlobal, float x1, float x2, float y_bottom, float y_top)
{
		// 1. Farben für die Eckpunkte definieren
		uint64_t color_bottom = COLOR_MAIN;

		int red_base = color_bottom >> 24;
		// Dynamische Farbe für die Spitze berechnen (je höher/kleiner das Y_top, desto röter)
		float height = y_bottom - y_top;
		int red_intensity = (int)(height * 1.2) + red_base; // Skalierungsfaktor anpassen
		if (red_intensity > 255)
				red_intensity = 255;

		uint64_t color_top = RGBA(red_intensity / 2, 165 - (red_intensity / 4),
								  255 - (red_intensity / 4), 0x80); // Oben wird es Rot

		// 2. Ein einziges Quad mit 4 individuellen Punktfarben zeichnen
		gsKit_prim_quad_gouraud(gsGlobal, x1, y_top, // Oben Links
								x2, y_top,			 // Oben Rechts
								x1, y_bottom,		 // Unten Links
								x2, y_bottom,		 // Unten Rechts
								1,					 // Z-Layer
								color_top, color_top, color_bottom, color_bottom);
}

void plotResult(GSGLOBAL *gsGlobal, const benchResult_t *result)
{

		u32 fadeBackground;
		for (size_t frames = 0; frames < 0x10; frames += 1) {
				// radius ~ frames
				fadeBackground = RGBA(0, 0, 0, 0x20);
				gsKit_prim_sprite(gsGlobal, PLOT_X + 1, PLOT_Y + 1, PLOT_X + PLOT_W,
								  PLOT_Y + PLOT_H, 1, fadeBackground);
				gsKit_vsync_wait();
				gsKit_queue_exec(gsGlobal);
		}

		// clear box and draw borders
		gs_draw_box(gsGlobal, PLOT_X, PLOT_Y, PLOT_X + PLOT_W, PLOT_Y + PLOT_H, COLOR_MAIN);

		// Auto Axis Scale

		double speed_max = (int)result->max_speed_kbps / 100 * 120;

		// printf("max speed = %d\n", (int)result->max_speed_kbps);

		if (result->max_speed_kbps < 4000.0)
				speed_max = 5000.0;

		if (result->max_speed_kbps < 1000.0)
				speed_max = 1700.0;

		if (result->max_speed_kbps < 100.0)
				speed_max = 170.0;

		if (result->max_speed_kbps < 10.0)
				speed_max = 50.0;

		// printf("speed axis = %d\n", (int)speed_max);

		double seek_max = result->avg_seektime_ms * 5.0;

		if (seek_max < result->max_seektime_ms)
				seek_max = result->max_seektime_ms * 1.2;

		/*
		if (result->max_seektime_ms > 80) {
				char seek_text[32];
				snprintf(seek_text, sizeof(seek_text), "Typ. Optical Drive 85 ms");
				int txt_y = PLOT_Y + PLOT_H - (int)85 * (float)(PLOT_H) / seek_max;
				scr_putStringColor(PLOT_X, txt_y + 1, seek_text, 0x00ff00);
				gsKit_prim_line(gsGlobal, PLOT_X, txt_y, PLOT_X + PLOT_W, txt_y, 1, 0xffffff);
		}

		*/

		gsKit_vsync_wait();
		gsKit_queue_exec(gsGlobal);

		const char *prefix = result->random ? "RND" : "SEQ";
		char blocksize_text[16];
		char title[64];

		if (result->blocksize < 1024)
				snprintf(blocksize_text, sizeof(blocksize_text), "%3dB", result->blocksize);
		else
				snprintf(blocksize_text, sizeof(blocksize_text), "%3dK",
						 (int)(result->blocksize / 1024));

		snprintf(title, sizeof(title), "%s%s ~%5.1f %s/s", prefix, blocksize_text,
				 result->avg_speed_kbps, kbunit);

		char seek_label[32];
		snprintf(seek_label, sizeof(seek_label), "~%5.2f ms", result->avg_seektime_ms);

		scr_putStringColor(PLOT_X + 192, PLOT_Y + 2, seek_label, COLOR_SEEK);

		snprintf(seek_label, sizeof(seek_label), "max%5.2f ms", result->max_seektime_ms);
		scr_putStringColor(PLOT_X + 192 - 2 * 8, PLOT_Y + 11, seek_label, COLOR_SEEK);

		scr_putString(PLOT_X + 2, PLOT_Y + 2, title);

		int recordCycles = sizeof(result->seektimes) / sizeof(result->seektimes[0]) - 1;
		if (recordCycles <= 0)
				return;

		int delta_x = PLOT_W / recordCycles;
		int y_bottom = PLOT_Y + PLOT_H;

		for (int i = 1; i < recordCycles; i++) {
				int px = PLOT_X + i * delta_x;
				int speed_y =
					PLOT_Y + PLOT_H - (int)(result->blockspeeds[i] / speed_max * (float)PLOT_H);
				int seek_y =
					PLOT_Y + PLOT_H - (int)(result->seektimes[i] / seek_max * (float)PLOT_H);

				draw_block_gradient(gsGlobal, px - delta_x / 2, px + delta_x / 2, y_bottom,
									speed_y);

				gsKit_prim_line(gsGlobal, px, PLOT_Y + PLOT_H - 1, px, seek_y, 0, COLOR_SEEK);
		}

		gsKit_vsync_wait();
		gsKit_queue_exec(gsGlobal);
		// gsKit_sync_flip(gsGlobal);
}





void renderResultOverview(GSGLOBAL *gsGlobal, const benchResult_t *result, int num)
{

		////gsKit_sync_flip(gsGlobal);

		gs_draw_box(gsGlobal, OVERVIEW_X, OVERVIEW_Y, OVERVIEW_X + OVERVIEW_W,
					OVERVIEW_Y + OVERVIEW_H, COLOR_MAIN);

		double max_speed = 0.0;
		double max_seek = 0.0;

		for (int i = 0; i < num; i++) {
				max_speed = max(max_speed, result[i].avg_speed_kbps) * 1.5;
				max_seek = max(max_seek, result[i].avg_seektime_ms) * 2;
		}

		if (max_seek < 100.0) {
				max_seek = 100.0;
		}

		if (max_seek < 10.0) {
				max_seek = 10.0;
		}
		char *prefix;
		char bar_text[32];
		int bar_width = 0;
		int bar_x = 0;
		int bar_y = 0;

		snprintf(bar_text, sizeof(bar_text), "Data:  %s", dataLabel[datafile]);
		scr_putString(OVERVIEW_X + 2, OVERVIEW_Y + 2, bar_text);

		snprintf(bar_text, sizeof(bar_text), "Mode:  %s", modeLabel[rmode]);
		scr_putString(OVERVIEW_X + 2, OVERVIEW_Y + 12, bar_text);

		snprintf(bar_text, sizeof(bar_text), "Guess: %s", guessStorage);
		scr_putString(OVERVIEW_X + 2, OVERVIEW_Y + 22, bar_text);

		snprintf(bar_text, sizeof(bar_text), "Results %s/s", kbunit);
		scr_putString(OVERVIEW_X + 170, OVERVIEW_Y + 2, bar_text);

		if (strlen(modelName) > 0) {
				snprintf(bar_text, sizeof(bar_text), "PS2 Model: %s", modelName);
				scr_putString(OVERVIEW_X + 2, OVERVIEW_Y + OVERVIEW_H - 9, bar_text);
		}

		for (int i = 0; i < num; i++) {

				// linear
				bar_width = (int)(result[i].avg_speed_kbps / max_speed * OVERVIEW_W);

				// log scale
				bar_width =
					(int)((OVERVIEW_W - 120) / (1 - log10(result[i].avg_speed_kbps / max_speed)));
				bar_x = OVERVIEW_X + 80;
				bar_y = OVERVIEW_Y + 12 * (i + 1) + 30;

				gsKit_prim_line(gsGlobal, OVERVIEW_X + 1, bar_y + 9, OVERVIEW_X + OVERVIEW_W - 1,
								bar_y + 9, 1, COLOR_WHITE_OPAQUE);

				if (result[i].random)
						prefix = "RND";
				else
						prefix = "SEQ";

				if (result[i].blocksize < 1024) {
						snprintf(bar_text, sizeof(bar_text), "%s %3dB", prefix,
								 result[i].blocksize);
				} else {
						snprintf(bar_text, sizeof(bar_text), "%s %3dK", prefix,
								 (int)result[i].blocksize / 1024);
				}
				scr_putStringColor(OVERVIEW_X + 2, bar_y, bar_text, 0xffffff);

				animate_bar(gsGlobal, bar_x, bar_y, bar_width, 7, COLOR_MAIN);
				// gsKit_prim_sprite(gsGlobal, bar_x, bar_y, bar_x+bar_width, bar_y + 7, 1,
				// COLOR_LIGHT);

				snprintf(bar_text, sizeof(bar_text), "%7.1f", result[i].avg_speed_kbps);
				scr_putString(OVERVIEW_X + OVERVIEW_W - 70, bar_y, bar_text);
		}

		char speed_text[16];
		snprintf(speed_text, sizeof(speed_text), "1xDVD 1.4 MB/s");
		int speed_x = bar_x + (int)((OVERVIEW_W - 120) / (1 - log10(1400 / max_speed)));
		scr_putStringColor(speed_x - 40, OVERVIEW_Y + OVERVIEW_H - 20, speed_text, 0xffffff);
		gsKit_prim_line(gsGlobal, speed_x, OVERVIEW_Y + 42, speed_x, OVERVIEW_Y + OVERVIEW_H - 20,
						1, COLOR_WHITE_OPAQUE);

		gsKit_vsync_wait();
		gsKit_queue_exec(gsGlobal);
		////gsKit_sync_flip(gsGlobal);
}

bool resetButtonsFlag = false;

void resetButtons() {
	resetButtonsFlag = true;
}

#define MAIN_MENU_XB1 MAIN_MENU_X
#define MAIN_MENU_XB2 (MAIN_MENU_X + 170)

#define MAIN_MENU_XL1 (MAIN_MENU_X + 20)
#define MAIN_MENU_XL2 (MAIN_MENU_XB2 + 20)
		

void drawButtonAndLabel(int button_id, char *label)
{
		static int row = 0;
		static int column = 1;
		
		
		

		if (resetButtonsFlag) {
				column = 1;
				row = 0;
				resetButtonsFlag = false;
		}

		row++;
		if (row > 4) {
				row = 1;
				column = 2;
		}

		if (button_id == -1)
				return; // skip entry

		int y = row * 16 + MAIN_MENU_Y - 2;
		int x_b = (column == 1) ? MAIN_MENU_XB1 : MAIN_MENU_XB2;
		int x_l = (column == 1) ? MAIN_MENU_XL1 : MAIN_MENU_XL2;

		scr_putString(x_l, y, label);
		drawButtonTexture(gsGlobal, x_b, y - 3, button_id);
}

#define TEX_SIZE 16
#define TOTAL_BUTTONS 11

// Offizielle PS2-Farben (Alpha darf maximal 0x80 für voll deckend betragen!)
#define C_TRANS GS_SETREG_RGBAQ(0x00, 0x00, 0x00, 0x00, 0x00) // Transparent
#define C_BG GS_SETREG_RGBAQ(0x22, 0x22, 0x26, 0x80, 0x00)	  // Dunkles Anthrazit für Buttons
#define C_SHAPE GS_SETREG_RGBAQ(0x3A, 0x3A, 0x42, 0x80, 0x00) // Grauer Rahmen für Schultertasten

// Originalgetreue PlayStation-Markenfarben
#define C_CROSS GS_SETREG_RGBAQ(0x4A, 0x7A, 0xF0, 0x80, 0x00)  // Klares Blau
#define C_CIRCLE GS_SETREG_RGBAQ(0xE5, 0x25, 0x30, 0x80, 0x00) // Klares Rot
#define C_TRI GS_SETREG_RGBAQ(0x00, 0xC0, 0x40, 0x80, 0x00)	   // Klares Grün
#define C_SQR GS_SETREG_RGBAQ(0xE0, 0x60, 0xB0, 0x80, 0x00)	   // Pink-Violett
#define C_WHITE GS_SETREG_RGBAQ(0xD5, 0xD5, 0xD5, 0x80, 0x00)  // Reinweiß für Text/Symbole

// Antialiasing (Alpha 0x35 sorgt für saubere, weiche Kanten auf der PS2)
#define AA_CROSS GS_SETREG_RGBAQ(0x4A, 0x7A, 0xF0, 0x35, 0x00)
#define AA_CIRCLE GS_SETREG_RGBAQ(0xE5, 0x25, 0x30, 0x35, 0x00)
#define AA_TRI GS_SETREG_RGBAQ(0x00, 0xC0, 0x40, 0x35, 0x00)
#define AA_SQR GS_SETREG_RGBAQ(0xE0, 0x60, 0xB0, 0x35, 0x00)
#define AA_WHITE GS_SETREG_RGBAQ(0xD5, 0xD5, 0xD5, 0x35, 0x00)

// Textur-Array für alle Tasten
GSTEXTURE textures[TOTAL_BUTTONS];

const char *button_names[TOTAL_BUTTONS] = {
	"Kreuz", "Kreis", "Dreieck", "Quadrat", "D-Pad", "Start", "Select", "L1", "L2", "R1", "R2"};

void init_tex(GSTEXTURE *tex)
{
		memset(tex, 0, sizeof(GSTEXTURE));
		tex->Width = TEX_SIZE;
		tex->Height = TEX_SIZE;
		tex->PSM = GS_PSM_CT32;
		tex->Clut = NULL;
		tex->ClutPSM = 0;
		tex->Filter = GS_FILTER_NEAREST;
		tex->Mem = memalign(128, TEX_SIZE * TEX_SIZE * 4);
		tex->Delayed = 0;
}

void generate_textures(GSGLOBAL *gsGlobal)
{
		for (int i = 0; i < TOTAL_BUTTONS; i++) {
				init_tex(&textures[i]);
		}

		// 16x16 Matrizen: 0=Trans, 1=Button-BG, 2=Symbol, 3=Antialiasing, 4=Rahmen

		u8 m_cross[16][16] = {{0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0},
							  {0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0},
							  {0, 1, 1, 2, 3, 1, 1, 1, 1, 1, 1, 3, 2, 1, 1, 0},
							  {1, 1, 3, 2, 2, 3, 1, 1, 1, 1, 3, 2, 2, 3, 1, 1},
							  {1, 1, 1, 3, 2, 2, 3, 1, 1, 3, 2, 2, 3, 1, 1, 1},
							  {1, 1, 1, 1, 3, 2, 2, 3, 3, 2, 2, 3, 1, 1, 1, 1},
							  {1, 1, 1, 1, 1, 3, 2, 2, 2, 2, 3, 1, 1, 1, 1, 1},
							  {1, 1, 1, 1, 1, 1, 3, 2, 2, 3, 1, 1, 1, 1, 1, 1},
							  {1, 1, 1, 1, 1, 1, 3, 2, 2, 3, 1, 1, 1, 1, 1, 1},
							  {1, 1, 1, 1, 1, 3, 2, 2, 2, 2, 3, 1, 1, 1, 1, 1},
							  {1, 1, 1, 1, 3, 2, 2, 3, 3, 2, 2, 3, 1, 1, 1, 1},
							  {1, 1, 1, 3, 2, 2, 3, 1, 1, 3, 2, 2, 3, 1, 1, 1},
							  {1, 1, 3, 2, 2, 3, 1, 1, 1, 1, 3, 2, 2, 3, 1, 1},
							  {0, 1, 1, 2, 3, 1, 1, 1, 1, 1, 1, 3, 2, 1, 1, 0},
							  {0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0},
							  {0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0}};

		u8 m_circle[16][16] = {{0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0},
							   {0, 0, 1, 1, 1, 1, 3, 2, 2, 3, 1, 1, 1, 1, 0, 0},
							   {0, 1, 1, 1, 3, 2, 2, 2, 2, 2, 2, 3, 1, 1, 1, 0},
							   {1, 1, 1, 3, 2, 2, 3, 1, 1, 3, 2, 2, 3, 1, 1, 1},
							   {1, 1, 3, 2, 2, 3, 1, 0, 0, 1, 3, 2, 2, 3, 1, 1},
							   {1, 1, 2, 2, 3, 1, 0, 0, 0, 0, 1, 3, 2, 2, 1, 1},
							   {1, 3, 2, 2, 1, 0, 0, 0, 0, 0, 0, 1, 2, 2, 3, 1},
							   {1, 2, 2, 3, 0, 0, 0, 0, 0, 0, 0, 0, 3, 2, 2, 1},
							   {1, 2, 2, 3, 0, 0, 0, 0, 0, 0, 0, 0, 3, 2, 2, 1},
							   {1, 3, 2, 2, 1, 0, 0, 0, 0, 0, 0, 1, 2, 2, 3, 1},
							   {1, 1, 2, 2, 3, 1, 0, 0, 0, 0, 1, 3, 2, 2, 1, 1},
							   {1, 1, 3, 2, 2, 3, 1, 0, 0, 1, 3, 2, 2, 3, 1, 1},
							   {1, 1, 1, 3, 2, 2, 3, 1, 1, 3, 2, 2, 3, 1, 1, 1},
							   {0, 1, 1, 1, 3, 2, 2, 2, 2, 2, 2, 3, 1, 1, 1, 0},
							   {0, 0, 1, 1, 1, 1, 3, 2, 2, 3, 1, 1, 1, 1, 0, 0},
							   {0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0}};

		u8 m_tri[16][16] = {{0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0},
							{0, 0, 1, 1, 1, 1, 1, 3, 2, 3, 1, 1, 1, 1, 0, 0},
							{0, 1, 1, 1, 1, 1, 3, 2, 2, 2, 3, 1, 1, 1, 1, 0},
							{0, 1, 1, 1, 1, 3, 2, 2, 1, 2, 2, 3, 1, 1, 1, 0},
							{1, 1, 1, 1, 1, 2, 2, 3, 0, 3, 2, 2, 1, 1, 1, 1},
							{1, 1, 1, 1, 3, 2, 2, 1, 0, 1, 2, 2, 3, 1, 1, 1},
							{1, 1, 1, 3, 2, 2, 1, 0, 0, 0, 1, 2, 2, 3, 1, 1},
							{1, 1, 1, 2, 2, 3, 0, 0, 0, 0, 0, 3, 2, 2, 1, 1},
							{1, 1, 3, 2, 2, 1, 0, 0, 0, 0, 0, 1, 2, 2, 3, 1},
							{1, 1, 2, 2, 1, 0, 0, 0, 0, 0, 0, 0, 1, 2, 2, 1},
							{1, 3, 2, 2, 3, 1, 1, 1, 1, 1, 1, 1, 3, 2, 2, 3},
							{1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1},
							{1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1},
							{0, 1, 1, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 1, 1, 0},
							{0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0},
							{0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0}};

		u8 m_sqr[16][16] = {{0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0},
							{0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0},
							{0, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 1, 0},
							{1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 1, 1},
							{1, 1, 1, 2, 2, 3, 1, 1, 1, 1, 3, 2, 2, 1, 1, 1},
							{1, 1, 1, 2, 2, 1, 0, 0, 0, 0, 1, 2, 2, 1, 1, 1},
							{1, 1, 1, 2, 2, 1, 0, 0, 0, 0, 1, 2, 2, 1, 1, 1},
							{1, 1, 1, 2, 2, 1, 0, 0, 0, 0, 1, 2, 2, 1, 1, 1},
							{1, 1, 1, 2, 2, 1, 0, 0, 0, 0, 1, 2, 2, 1, 1, 1},
							{1, 1, 1, 2, 2, 1, 0, 0, 0, 0, 1, 2, 2, 1, 1, 1},
							{1, 1, 1, 2, 2, 1, 0, 0, 0, 0, 1, 2, 2, 1, 1, 1},
							{1, 1, 1, 2, 2, 3, 1, 1, 1, 1, 3, 2, 2, 1, 1, 1},
							{1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 1, 1},
							{0, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 1, 0},
							{0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0},
							{0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0}};

		u8 m_dpad[16][16] = {{0, 0, 0, 0, 0, 1, 2, 2, 2, 2, 1, 0, 0, 0, 0, 0},
							 {0, 0, 0, 0, 0, 1, 2, 2, 2, 2, 1, 0, 0, 0, 0, 0},
							 {0, 0, 0, 0, 0, 1, 2, 3, 3, 2, 1, 0, 0, 0, 0, 0},
							 {0, 0, 0, 0, 0, 1, 2, 1, 1, 2, 1, 0, 0, 0, 0, 0},
							 {0, 0, 0, 0, 0, 1, 2, 1, 1, 2, 1, 0, 0, 0, 0, 0},
							 {1, 1, 1, 1, 1, 1, 3, 1, 1, 3, 1, 1, 1, 1, 1, 1},
							 {2, 2, 2, 2, 2, 3, 1, 0, 0, 1, 3, 2, 2, 2, 2, 2},
							 {2, 2, 3, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 3, 2, 2},
							 {2, 2, 3, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 3, 2, 2},
							 {2, 2, 2, 2, 2, 3, 1, 0, 0, 1, 3, 2, 2, 2, 2, 2},
							 {1, 1, 1, 1, 1, 1, 3, 1, 1, 3, 1, 1, 1, 1, 1, 1},
							 {0, 0, 0, 0, 0, 1, 2, 1, 1, 2, 1, 0, 0, 0, 0, 0},
							 {0, 0, 0, 0, 0, 1, 2, 1, 1, 2, 1, 0, 0, 0, 0, 0},
							 {0, 0, 0, 0, 0, 1, 2, 3, 3, 2, 1, 0, 0, 0, 0, 0},
							 {0, 0, 0, 0, 0, 1, 2, 2, 2, 2, 1, 0, 0, 0, 0, 0},
							 {0, 0, 0, 0, 0, 1, 2, 2, 2, 2, 1, 0, 0, 0, 0, 0}};

		u8 m_start[16][16] = {{0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0},
							  {0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0},
							  {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
							  {1, 1, 2, 2, 2, 1, 2, 2, 2, 2, 1, 2, 2, 1, 1, 1},
							  {1, 1, 2, 1, 1, 1, 1, 2, 1, 1, 1, 2, 1, 2, 1, 1},
							  {1, 1, 2, 2, 2, 1, 1, 2, 1, 1, 1, 2, 2, 2, 1, 1},
							  {1, 1, 1, 1, 2, 1, 1, 2, 1, 1, 1, 2, 1, 2, 1, 1},
							  {1, 1, 2, 2, 2, 1, 1, 2, 1, 1, 1, 2, 1, 2, 1, 1},
							  {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
							  {1, 1, 2, 2, 2, 1, 2, 2, 2, 1, 1, 1, 1, 1, 1, 1},
							  {1, 1, 2, 1, 2, 1, 1, 2, 1, 1, 1, 1, 1, 1, 1, 1},
							  {1, 1, 2, 2, 2, 1, 1, 2, 1, 1, 1, 1, 1, 1, 1, 1},
							  {1, 1, 2, 1, 2, 1, 1, 2, 1, 1, 1, 1, 1, 1, 1, 1},
							  {1, 1, 2, 1, 2, 1, 1, 2, 1, 1, 1, 1, 1, 1, 1, 1},
							  {0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0},
							  {0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0}};

		u8 m_select[16][16] = {{0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0},
							   {0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0},
							   {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
							   {1, 1, 2, 2, 2, 1, 2, 2, 2, 1, 2, 1, 1, 1, 1, 1},
							   {1, 1, 2, 1, 1, 1, 2, 1, 1, 1, 2, 1, 1, 1, 1, 1},
							   {1, 1, 2, 2, 2, 1, 2, 2, 1, 1, 2, 1, 1, 1, 1, 1},
							   {1, 1, 1, 1, 2, 1, 2, 1, 1, 1, 2, 1, 1, 1, 1, 1},
							   {1, 1, 2, 2, 2, 1, 2, 2, 2, 1, 2, 2, 2, 1, 1, 1},
							   {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
							   {1, 1, 2, 2, 2, 1, 2, 2, 2, 1, 2, 2, 2, 1, 1, 1},
							   {1, 1, 2, 1, 1, 1, 2, 1, 1, 1, 1, 2, 1, 1, 1, 1},
							   {1, 1, 2, 2, 1, 1, 2, 1, 1, 1, 1, 2, 1, 1, 1, 1},
							   {1, 1, 2, 1, 1, 1, 2, 1, 1, 1, 1, 2, 1, 1, 1, 1},
							   {1, 1, 2, 2, 2, 1, 2, 2, 2, 1, 1, 2, 1, 1, 1, 1},
							   {0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0},
							   {0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0}};

		u8 m_l1[16][16] = {{0, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 0},
						   {4, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
						   {4, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
						   {4, 2, 1, 1, 2, 1, 1, 1, 1, 2, 1, 1, 1, 1, 1, 1}, // L  1
						   {4, 2, 1, 1, 2, 1, 1, 1, 2, 2, 1, 1, 1, 1, 1, 1},
						   {4, 2, 1, 1, 2, 1, 1, 1, 1, 2, 1, 1, 1, 1, 1, 1},
						   {4, 2, 1, 1, 2, 1, 1, 1, 1, 2, 1, 1, 1, 1, 1, 1},
						   {4, 2, 1, 1, 2, 2, 2, 1, 2, 2, 2, 1, 1, 1, 1, 1},
						   {4, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
						   {4, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
						   {4, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
						   {4, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
						   {4, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
						   {4, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
						   {4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4},
						   {0, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 0}};

		u8 m_l2[16][16] = {{0, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 0},
						   {4, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
						   {4, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
						   {4, 2, 1, 1, 2, 1, 1, 1, 2, 2, 2, 1, 1, 1, 1, 1}, // L  2
						   {4, 2, 1, 1, 2, 1, 1, 1, 1, 1, 2, 1, 1, 1, 1, 1},
						   {4, 2, 1, 1, 2, 1, 1, 1, 2, 2, 2, 1, 1, 1, 1, 1},
						   {4, 2, 1, 1, 2, 1, 1, 1, 2, 1, 1, 1, 1, 1, 1, 1},
						   {4, 2, 1, 1, 2, 2, 2, 1, 2, 2, 2, 1, 1, 1, 1, 1},
						   {4, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
						   {4, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
						   {4, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
						   {4, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
						   {4, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
						   {4, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
						   {4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4},
						   {0, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 0}};

		u8 m_r1[16][16] = {{4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 0},
						   {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 4},
						   {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 4},
						   {1, 1, 2, 2, 2, 1, 1, 1, 1, 2, 1, 1, 1, 1, 2, 4}, // R  1
						   {1, 1, 2, 1, 2, 1, 1, 1, 2, 2, 1, 1, 1, 1, 2, 4},
						   {1, 1, 2, 2, 2, 1, 1, 1, 1, 2, 1, 1, 1, 1, 2, 4},
						   {1, 1, 2, 1, 2, 1, 1, 1, 1, 2, 1, 1, 1, 1, 2, 4},
						   {1, 1, 2, 1, 2, 1, 1, 1, 2, 2, 2, 1, 1, 1, 2, 4},
						   {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 4},
						   {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 4},
						   {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 4},
						   {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 4},
						   {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 4},
						   {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 4},
						   {4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4},
						   {0, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 0}};

		u8 m_r2[16][16] = {{4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 0},
						   {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 4},
						   {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 4},
						   {1, 1, 2, 2, 2, 1, 1, 2, 2, 2, 1, 1, 1, 1, 2, 4}, // R  2
						   {1, 1, 2, 1, 2, 1, 1, 1, 1, 2, 1, 1, 1, 1, 2, 4},
						   {1, 1, 2, 2, 2, 1, 1, 2, 2, 2, 1, 1, 1, 1, 2, 4},
						   {1, 1, 2, 1, 2, 1, 1, 2, 1, 1, 1, 1, 1, 1, 2, 4},
						   {1, 1, 2, 1, 2, 1, 1, 2, 2, 2, 1, 1, 1, 1, 2, 4},
						   {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 4},
						   {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 4},
						   {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 4},
						   {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 4},
						   {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 4},
						   {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 4},
						   {4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4},
						   {0, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 0}};
		// Pointer-Array zur Schleifenverarbeitung
		u8(*masks[TOTAL_BUTTONS])[16] = {m_cross,  m_circle, m_tri, m_sqr, m_dpad, m_start,
										 m_select, m_l1,	 m_l2,	m_r1,  m_r2};
		// Farb-Zuweisung pro Textur
		for (int b = 0; b < TOTAL_BUTTONS; b++) {
				// HIER KORRIGIERT: u32* (Pointer), kein Cast der Adresse auf u32
				u32 *p = (u32 *)textures[b].Mem;

				u64 c_main = C_WHITE, c_aa = AA_WHITE;
				if (b == BTN_CROSS) {
						c_main = C_CROSS;
						c_aa = AA_CROSS;
				}
				if (b == BTN_CIRCLE) {
						c_main = C_CIRCLE;
						c_aa = AA_CIRCLE;
				}
				if (b == BTN_TRIANGLE) {
						c_main = C_TRI;
						c_aa = AA_TRI;
				}
				if (b == BTN_SQUARE) {
						c_main = C_SQR;
						c_aa = AA_SQR;
				}
				if (b >= BTN_L1) {
						c_main = C_WHITE;
						c_aa = AA_WHITE;
				} // Textfarbe Weiß im Inneren

				for (int y = 0; y < TEX_SIZE; y++) {
						for (int x = 0; x < TEX_SIZE; x++) {
								u8 val = masks[b][y][x];
								int idx = y * TEX_SIZE + x;

								// Nun funktioniert p[idx], da p ein korrekter Pointer ist
								if (val == 0)
										p[idx] = (u32)C_TRANS;
								else if (val == 1)
										p[idx] = (u32)C_BG;
								else if (val == 2)
										p[idx] = (u32)c_main;
								else if (val == 3)
										p[idx] = (u32)c_aa;
								else if (val == 4)
										p[idx] = (u32)C_SHAPE;
						}
				}
		}
		int buffer_size = TEX_SIZE * TEX_SIZE * 4; // Width * Height * 4 Bytes per Pixel
		u32 vram_size = gsKit_texture_size(TEX_SIZE, TEX_SIZE, GS_PSM_CT32);
		for (int i = 0; i < TOTAL_BUTTONS; i++) {
				textures[i].Vram = gsKit_vram_alloc(gsGlobal, vram_size, GSKIT_ALLOC_USERBUFFER);
				// Korrektes Pointer-Arithmetik-Ende für SyncDCache berechnen
				SyncDCache(textures[i].Mem, (u8 *)textures[i].Mem + buffer_size);
				gsKit_texture_upload(gsGlobal, &textures[i]);
		}
}

void drawButtonTexture(GSGLOBAL *gsGlobal, int x, int y, int button_id)
{
		int size = TEX_SIZE;
		if (button_id < 5)
				size = 12;
		if (button_id >= 0 && button_id < TOTAL_BUTTONS) {
				u64 whiteMask = GS_SETREG_RGBAQ(0x80, 0x80, 0x80, 0x80, 0x00); // vertex color
				gsKit_prim_sprite_texture(gsGlobal, &textures[button_id], x, y, 0, 0, x + size,
										  y + size, TEX_SIZE, TEX_SIZE, 1, whiteMask);
		}
}


#define ANIMATE_BAR_DELTAPX 4
void animate_bar(GSGLOBAL *gsGlobal, int x, int y, int w, int h, u32 color)
{

		for (int i = 0; i <= w + ANIMATE_BAR_DELTAPX; i += ANIMATE_BAR_DELTAPX) {
				int red_intensity = (int)(i * 2); // Skalierungsfaktor anpassen
				if (red_intensity > 255)
						red_intensity = 255;

				uint64_t c = RGBA(red_intensity / 2, 165 - (red_intensity / 4),
								  255 - (red_intensity / 4), 0x80);

				gsKit_prim_sprite(gsGlobal, x + i, y, x + i + ANIMATE_BAR_DELTAPX, y + h, 1, c);

				// gsKit_prim_sprite(gsGlobal, x, y, x + i, y + h, 1, color);
				gsKit_vsync_wait();
				gsKit_queue_exec(gsGlobal);
		}
		gsKit_prim_line(gsGlobal, x, y + h - 1, x + w, y + h - 1, 1, COLOR_WHITE_OPAQUE);
}


