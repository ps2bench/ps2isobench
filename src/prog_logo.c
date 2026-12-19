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


#include "prog_logo.h"

#define LOGO_WIDTH 600
#define LOGO_HEIGHT 50

#define RGBA(r, g, b, a) ((u64)(r) | ((u64)(g) << 8) | ((u64)(b) << 16) | ((u64)(a) << 24))

#define COLOR_SHADOW RGBA(0, 0, 12, 0x40)
#define COLOR_OUTLINE RGBA(45, 20, 160, 0x80)
#define COLOR_MAIN RGBA(20, 95, 235, 0x80)
#define COLOR_LIGHT RGBA(130, 225, 255, 0x80)

//---------------- ORB ANIMATION ----------------------------------
GSTEXTURE dynamicOrbTexture;
#define ORB_TX_SIZE (16)
u32 orbVertexColor = RGBA(0x40, 0x80, 0x80, 0x50); // must be within 0x00 to 0x80
#define ORB_RADIUS (ORB_TX_SIZE / 2)

// Erstellt eine quadratische Orb-Textur komplett im Code
void create_code_based_orb(GSGLOBAL *gsGlobal, int size)
{

		memset(&dynamicOrbTexture, 0, sizeof(GSTEXTURE));
		// 1. Textur-Struktur initialisieren
		dynamicOrbTexture.Width = size;
		dynamicOrbTexture.Height = size;
		dynamicOrbTexture.PSM = GS_PSM_CT32; // 32-Bit RGBA (Wichtig für Alpha-Blending!)
		dynamicOrbTexture.Clut = NULL;
		dynamicOrbTexture.ClutPSM = 0;
		dynamicOrbTexture.Filter = GS_FILTER_LINEAR;
		dynamicOrbTexture.Delayed = 0; // Upload immediately to VRAM

		// 2. Speicher im EE-RAM für die rohen Pixel reservieren
		// 64-Byte-Ausrichtung ist für den DMA-Transfer zum GS zwingend erforderlich!
		int buffer_size = size * size * 4; // Width * Height * 4 Bytes per Pixel
		uint32_t *pixel_buffer = (uint32_t *)memalign(64, buffer_size);

		float center = (size - 1) / 2.0f;
		float max_radius = size / 2.0f;

		// 3. Die Pixelmatrix mathematisch füllen
		for (int y = 0; y < size; y++) {
				for (int x = 0; x < size; x++) {
						// Abstand des aktuellen Pixels zum Mittelpunkt berechnen
						float dx = x - center;
						float dy = y - center;
						float distance = sqrtf(dx * dx + dy * dy);

						uint8_t r = 255;
						uint8_t g = 255;
						uint8_t b = 255;
						uint8_t a = 0;

						if (distance < max_radius) {
								// Exponentieller oder linearer Verlauf für die Weichheit am Rand
								// Je näher am Rand (distance nah an max_radius), desto kleiner wird
								// der Alpha-Wert
								float factor = 1.0 - (distance / max_radius);

								// Für einen besonders weichen, organischen Verlauf nutzen wir
								// Quadratbildung
								a = (uint8_t)(factor * factor * 0x80);
						} else {
								a = 0x00; // Außerhalb des Kreises komplett unsichtbar
						}
						// Die 4 Farbkanäle in ein einziges 32-Bit-Wort packen (RGBA-Reihenfolge der
						// PS2 beachten)
						int pixel_index = y * size + x;
						pixel_buffer[pixel_index] = (a << 24) | (b << 16) | (g << 8) | r;
				}
		}

		// VRAM Setup

		u32 vram_size = gsKit_texture_size(size, size, GS_PSM_CT32);
		dynamicOrbTexture.Vram = gsKit_vram_alloc(gsGlobal, vram_size, GSKIT_ALLOC_USERBUFFER);
		// 4. Den Pixel-Puffer an gsKit übergeben
		dynamicOrbTexture.Mem = (void *)pixel_buffer;
		SyncDCache(pixel_buffer, (uint8_t *)pixel_buffer + buffer_size);
		// 5. Die Textur in den Videospeicher (VRAM) des GS hochladen
		gsKit_texture_upload(gsGlobal, &dynamicOrbTexture);

		// HINWEIS: Du darfst den 'pixel_buffer' hier NICHT sofort mit free() löschen,
		// da gsKit ihn bei VRAM-Bereinigungen oder Modus-Wechseln eventuell neu hochladen muss.
}

//------------

#define num_orbs 7 // SONY uses 7

int orbAniStep = 120; // init

u32 colorOrb = RGBA(127, 255, 255, 0x80);
u32 colorOrbShade = RGBA(127, 255, 255, 0x65);
u32 colorOrbShade2 = RGBA(127, 255, 255, 0x30);
u32 COLOR_BL_OPAQUE = RGBA(0, 0, 0, 0x00);
u32 COLOR_BL_FADE = RGBA(0, 0, 0, 0x20);

int orbSize = 5;
int orbSize2 = 3;
int orbSize3 = 1;

unsigned int max_radius = 0;

bool clearOrbFrame = true;

void PS2ReadBenchmarkOrb_Init(GSGLOBAL *gsGlobal)
{
		srand((unsigned)time(NULL));
		orbAniStep = rand() % 3600;
		create_code_based_orb(gsGlobal, ORB_TX_SIZE);
}

void PS2ReadBenchmarkOrb_Reset()
{

		max_radius = 0;
}

void PS2ReadBenchmarkOrb_Clear(bool val)
{

		clearOrbFrame = val;
}

void clearOrbAnimation(GSGLOBAL *gsGlobal, int x_c, int y_c, int radius)
{

		gsKit_prim_sprite(gsGlobal, x_c - radius - orbSize, y_c - radius - orbSize,
						  x_c + radius + orbSize, y_c + radius + orbSize, 1, 0x0);
}

void PS2ReadBenchmarkOrb_Animate(GSGLOBAL *gsGlobal, int x_c, int y_c, int radius)
{

		static int x_c_saved = 0;
		static int y_c_saved = 0;

		if (radius > max_radius)
				max_radius = radius;

		if (x_c < 0 || y_c < 0) {
				x_c = x_c_saved;
				y_c = y_c_saved;
		} else {
				x_c_saved = x_c;
				y_c_saved = y_c;
		}

		static float phase = 0;
		static float tilt_x = 0;
		static float tilt_y = 0;

		static float tilt_x_speed = 8;
		static float tilt_y_speed = 12;

		// radius = 100;
		static float orb_speed = 13;

		orbAniStep++;
		if (orbAniStep < 0 || orbAniStep >= 3600)
				orbAniStep = 0;

		static int x;
		static int y;

		tilt_x = ((float)orbAniStep * tilt_x_speed * 3.1414 / 3600);
		tilt_y = ((float)orbAniStep * tilt_y_speed * 3.1414 / 3600);

		if (clearOrbFrame)
				gsKit_prim_sprite(gsGlobal, x_c - max_radius - ORB_RADIUS,
								  y_c - max_radius - ORB_RADIUS, x_c + max_radius + ORB_RADIUS,
								  y_c + max_radius + ORB_RADIUS, 1, COLOR_BL_FADE);

		gsKit_set_primalpha(gsGlobal, GS_SETREG_ALPHA(0, 2, 0, 1, 0), 0); // particle blending on
		for (int i = 0; i < num_orbs; i++) {

				phase = ((float)orbAniStep * 3.141 / 1800 * (orb_speed + i));

				// sin and cos expect radians

				x = x_c +
					radius * (cos(tilt_y) * cos(phase) + sin(tilt_y) * sin(tilt_x) * sin(phase));

				y = y_c + radius * cos(tilt_x) * sin(phase);

				/*

				if (radius > 20) {
					gsKit_prim_sprite(gsGlobal, x-orbSize, y-orbSize, x + orbSize, y + orbSize, 1,
				cOS2);
				}

				gsKit_prim_sprite(gsGlobal, x-orbSize2, y-orbSize2, x + orbSize2, y + orbSize2, 1,
				cOS);

				gsKit_prim_sprite(gsGlobal, x-orbSize3, y-orbSize3, x + orbSize3, y + orbSize3, 1,
				cO);
				 */

				// 2. Koordinaten für das Rechteck (Sprite) berechnen
				float x1 = x - ORB_RADIUS;
				float y1 = y - ORB_RADIUS;
				float x2 = x + ORB_RADIUS;
				float y2 = y + ORB_RADIUS;

				// 4. Das Sprite mit Texturkoordinaten an den GS senden
				// Parameter: gsGlobal, Textur-Pointer,
				//            X1, Y1 (Oben Links),  U1, V1 (Textur Start 0,0)
				//            X2, Y2 (Unten Rechts), U2, V2 (Textur Ende Breite,Höhe)
				//            Z-Layer, Farbe
				gsKit_prim_sprite_texture(gsGlobal, &dynamicOrbTexture, x1, y1, 0.0f, 0.0f, x2, y2,
										  (float)dynamicOrbTexture.Width,
										  (float)dynamicOrbTexture.Height, 1, orbVertexColor);
		}
		gsKit_set_primalpha(gsGlobal, GS_SETREG_ALPHA(0, 1, 0, 1, 0), 0); // particle blending off

		gsKit_vsync_wait();
		gsKit_queue_exec(gsGlobal);
}

/*
---------------- LOGO ANIMATION ----------------------------------

*/

typedef struct {
		int x1;
		int y1;
		int x2;
		int y2;
} LogoStroke;

static void logo_line(GSGLOBAL *gsGlobal, int x1, int y1, int x2, int y2, u64 color)
{
		gsKit_prim_line(gsGlobal, x1, y1, x2, y2, 1, color);
}

/*
 * Coordinates use a 10x14 design grid.
 *
 * These are original geometric glyphs with a wide, extended appearance.
 */
static const LogoStroke glyph_P[] = {{0, 14, 0, 0},	 {0, 0, 7, 0},	{7, 0, 10, 3},
									 {10, 3, 10, 5}, {10, 5, 7, 8}, {7, 8, 0, 8}};

static const LogoStroke glyph_S[] = {{10, 0, 2, 0},	  {2, 0, 0, 2},	   {0, 2, 0, 5},
									 {0, 5, 2, 7},	  {2, 7, 8, 7},	   {8, 7, 10, 9},
									 {10, 9, 10, 12}, {10, 12, 8, 14}, {8, 14, 0, 14}};

static const LogoStroke glyph_2[] = {{0, 3, 2, 0},	 {2, 0, 8, 0},	 {8, 0, 10, 3},
									 {10, 3, 10, 5}, {10, 5, 0, 14}, {0, 14, 10, 14}};

static const LogoStroke glyph_R[] = {{0, 14, 0, 0}, {0, 0, 7, 0}, {7, 0, 10, 3}, {10, 3, 10, 5},
									 {10, 5, 7, 8}, {0, 8, 7, 8}, {5, 8, 10, 14}};

static const LogoStroke glyph_e[] = {
	{10, 6, 2, 6}, {2, 6, 0, 8}, {0, 8, 2, 14}, {2, 14, 10, 14}, {2, 10, 8, 10}};

static const LogoStroke glyph_a[] = {{0, 14, 2, 6}, {2, 6, 8, 6}, {8, 6, 10, 14}, {2, 10, 8, 10}};

static const LogoStroke glyph_d[] = {
	/*
	 * Tall right-side ascender.
	 */
	{8, 0, 8, 14},

	/*
	 * Lowercase bowl.
	 */
	{8, 6, 2, 6},
	{2, 6, 0, 8},
	{0, 8, 0, 12},
	{0, 12, 2, 14},
	{2, 14, 8, 14}};

static const LogoStroke glyph_B[] = {{0, 14, 0, 0},	  {0, 0, 7, 0},	 {7, 0, 10, 3}, {10, 3, 10, 5},
									 {10, 5, 7, 7},	  {0, 7, 7, 7},	 {7, 7, 10, 9}, {10, 9, 10, 12},
									 {10, 12, 7, 14}, {0, 14, 7, 14}};

static const LogoStroke glyph_n[] = {{0, 14, 0, 6}, {0, 6, 7, 6}, {7, 6, 10, 9}, {10, 9, 10, 14}};

static const LogoStroke glyph_c[] = {{10, 6, 2, 6}, {2, 6, 0, 8}, {0, 8, 2, 14}, {2, 14, 10, 14}};

static const LogoStroke glyph_h[] = {{0, 0, 0, 14}, {0, 6, 7, 6}, {7, 6, 10, 9}, {10, 9, 10, 14}};

static const LogoStroke glyph_m[] = {{0, 14, 0, 6}, {0, 6, 5, 6},  {5, 6, 5, 14},
									 {5, 6, 8, 6},	{8, 6, 10, 9}, {10, 9, 10, 14}};

static const LogoStroke glyph_r[] = {{0, 14, 0, 6}, {0, 6, 7, 6}, {7, 6, 10, 9}};

static const LogoStroke glyph_k[] = {{0, 0, 0, 14}, {10, 6, 0, 10}, {4, 8, 10, 14}};

static const LogoStroke glyph_I[] = {{2, 0, 8, 0}, {5, 0, 5, 14}, {2, 14, 8, 14}};

static const LogoStroke glyph_O[] = {{2, 0, 8, 0},	  {8, 0, 10, 2},  {10, 2, 10, 12},
									 {10, 12, 8, 14}, {8, 14, 2, 14}, {2, 14, 0, 12},
									 {0, 12, 0, 2},	  {0, 2, 2, 0}};

static const LogoStroke *get_glyph(char c, int *count)
{
		switch (c) {
		case 'P':
				*count = sizeof(glyph_P) / sizeof(glyph_P[0]);
				return glyph_P;

		case 'S':
				*count = sizeof(glyph_S) / sizeof(glyph_S[0]);
				return glyph_S;

		case '2':
				*count = sizeof(glyph_2) / sizeof(glyph_2[0]);
				return glyph_2;

		case 'R':
				*count = sizeof(glyph_R) / sizeof(glyph_R[0]);
				return glyph_R;

		case 'e':
				*count = sizeof(glyph_e) / sizeof(glyph_e[0]);
				return glyph_e;

		case 'a':
				*count = sizeof(glyph_a) / sizeof(glyph_a[0]);
				return glyph_a;

		case 'd':
				*count = sizeof(glyph_d) / sizeof(glyph_d[0]);
				return glyph_d;

		case 'B':
				*count = sizeof(glyph_B) / sizeof(glyph_B[0]);
				return glyph_B;

		case 'n':
				*count = sizeof(glyph_n) / sizeof(glyph_n[0]);
				return glyph_n;

		case 'c':
				*count = sizeof(glyph_c) / sizeof(glyph_c[0]);
				return glyph_c;

		case 'h':
				*count = sizeof(glyph_h) / sizeof(glyph_h[0]);
				return glyph_h;

		case 'm':
				*count = sizeof(glyph_m) / sizeof(glyph_m[0]);
				return glyph_m;

		case 'r':
				*count = sizeof(glyph_r) / sizeof(glyph_r[0]);
				return glyph_r;

		case 'k':
				*count = sizeof(glyph_k) / sizeof(glyph_k[0]);
				return glyph_k;
		case 'I':
				*count = sizeof(glyph_I) / sizeof(glyph_I[0]);
				return glyph_I;

		case 'O':
				*count = sizeof(glyph_O) / sizeof(glyph_O[0]);
				return glyph_O;
		}

		*count = 0;
		return 0;
}

static void draw_vector_glyph(GSGLOBAL *gsGlobal, char character, int x, int y, int scale,
							  int offset_x, int offset_y, u64 color)
{
		const LogoStroke *glyph;
		int count;
		int i;

		glyph = get_glyph(character, &count);

		if (glyph == 0)
				return;

		for (i = 0; i < count; i++) {
				logo_line(gsGlobal, x + glyph[i].x1 * scale + offset_x,
						  y + glyph[i].y1 * scale + offset_y, x + glyph[i].x2 * scale + offset_x,
						  y + glyph[i].y2 * scale + offset_y, color);
		}
}

static void draw_vector_text(GSGLOBAL *gsGlobal, const char *text, int x, int y, int scale,
							 int offset_x, int offset_y, u64 color)
{
		while (*text != '\0') {
				if (*text == ' ') {
						x += 8 * scale;
				} else {
						draw_vector_glyph(gsGlobal, *text, x, y, scale, offset_x, offset_y, color);

						x += 13 * scale;
				}

				text++;
		}
}

int wave_offset = 0;
int wave_amp = 255;
static void draw_vector_text_wave(GSGLOBAL *gsGlobal, const char *text, int x, int y0, int scale,
								  int offset_x, int offset_y, u64 color)
{

		
		while (*text != '\0') {
				if (wave_offset > 255)
						wave_offset = 255;

				double radians = wave_offset * M_PI / 20.0 + x/2.0;
				int y = y0 + (int)(sin(radians) * wave_amp / 30);
				static u64 c = 0;
				
				if (color > 0) { 
								  
				
					  c = color+RGBA(wave_offset / 10, 0,0,0) - RGBA(0,(x+wave_offset)/4,wave_offset/10,0);
				} else {
					c = color;
				}
				

				if (*text == ' ') {
						x += 8 * scale;
				} else {
						draw_vector_glyph(gsGlobal, *text, x, y, scale, offset_x, offset_y, c); 

						x += 13 * scale;
				}

				text++;
		}
}

void PS2ReadBenchmarkLogo_InitAnimation(GSGLOBAL *gsGlobal, int x, int y)
{
		const char *text = "PS2 ISO Benchmark";
		
		x = x +3;
		const int scale = 2;
		// const int text_x = x + (LOGO_WIDTH - text_width) / 2;
		const int text_x = x + 10;
		const int text_y = y + 20;

		u32 fadeBackground;

		// fade out previous displayed
		for (int i = 0x00; i <= 0x80; i += 3) {
				fadeBackground = RGBA(0, 0, 0, i);
				gsKit_prim_sprite(gsGlobal, 0, 0, 640, gsGlobal->Height, 1, fadeBackground);
				gsKit_vsync_wait();
				gsKit_queue_exec(gsGlobal);
		}

		// Unanimated Logo
		/*
		 * Shadow.
		 */
		draw_vector_text(gsGlobal, text, text_x, text_y, scale, 6, 6, COLOR_SHADOW);

		/*
		 * Purple extrusion.
		 */
		draw_vector_text(gsGlobal, text, text_x, text_y, scale, 2, 2, COLOR_OUTLINE);

		/*
		 * Main blue geometric lettering.
		 */
		draw_vector_text(gsGlobal, text, text_x, text_y, scale, 0, 0, COLOR_MAIN);

		for (int i = 0; i <= 0x80; i += 1) {

				// draw logo
				// draw_vector_text_wave(gsGlobal, text, text_x, text_y, scale, 0, -1,
				// COLOR_BL_OPAQUE);
				wave_offset = i;
				wave_amp = 2*(128 - wave_offset);
				draw_vector_text_wave(gsGlobal, text, text_x, text_y, scale, 0, -1, COLOR_LIGHT);

				// fade in logo

				fadeBackground = RGBA(0, 0, 0, 0x80 - i);
				gsKit_prim_sprite(gsGlobal, 0, 0, 640, gsGlobal->Height, 1, fadeBackground);

				gsKit_vsync_wait();
				gsKit_queue_exec(gsGlobal);
				// gsKit_sync_flip(gsGlobal);
		}
		
		gsKit_set_primalpha(gsGlobal, GS_SETREG_ALPHA(0, 2, 0, 1, 0), 0); // particle blending on
		for (int i = 0; i <= 3; i += 1) {
		
			
			draw_vector_text_wave(gsGlobal, text, text_x-i, text_y, scale, 0, -1, COLOR_LIGHT);
			 
			
			
			fadeBackground = RGBA(0, 0, 0, 0x70);
			gsKit_prim_sprite(gsGlobal, 0, 0, 640, gsGlobal->Height, 1, fadeBackground);

			
			gsKit_vsync_wait();
			gsKit_queue_exec(gsGlobal);
		}
		gsKit_set_primalpha(gsGlobal, GS_SETREG_ALPHA(0, 1, 0, 1, 0), 0); // particle blending off
		draw_vector_text_wave(gsGlobal, text, text_x-3, text_y, scale, 0, 1, COLOR_LIGHT);
		gsKit_vsync_wait();
		gsKit_queue_exec(gsGlobal);
}

int step = -999;
int step_delta = +2;
void PS2ReadBenchmarkLogo_Animate(GSGLOBAL *gsGlobal, int x, int y, int amp)
{
		const char *text = "PS2 ISO Benchmark";
		x = x +2;
		const int scale = 2;
		// const int text_x = x + (LOGO_WIDTH - text_width) / 2;
		const int text_x = x + 10;
		const int text_y = y + 20;

		if (step == -999)
				step = wave_offset;
		else
				step += step_delta;

		if (step < 1 || step > 128)
				step_delta = -step_delta;

		if (step < 1)
				step = 0;

		if (step > 128)
				step = 128;

		wave_offset = step;
		wave_amp = amp;

		draw_vector_text_wave(gsGlobal, text, text_x, text_y, scale, 0, -1, COLOR_LIGHT);

		gsKit_vsync_wait();
		gsKit_queue_exec(gsGlobal);
		// //gsKit_sync_flip(gsGlobal);
}
