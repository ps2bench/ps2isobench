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

#include "modelname.h"

int sceCdRM_CUSTOM(char *ModelName, u32 *stat)
{
		unsigned char rdata[17] __attribute__((aligned(64)));
		unsigned char sdata;
		int result1;

		// 1. Ersten Block anfordern (Index 0)
		sdata = 0;
		result1 = sceCdApplySCmd(0x17, &sdata, 1, rdata);

		*stat = rdata[0];

		memcpy(ModelName, &rdata[1], 16);

		// WICHTIG: Kurze Pause, damit der CDVD-Controller bereit für den nächsten Befehl ist
		sceCdSync(0);
		/*
		// 2. Zweiten Block anfordern (Index 1)
		sdata = 1;
		result2 = sceCdApplySCmd(0x17, &sdata, 1, rdata2);
		*stat |= rdata2[0];
		memcpy(&ModelName[8], &rdata2[1], 8);
		*/

		// String-Terminierung garantieren
		ModelName[16] = '\0';

		printf("MODELNAME: %s\n", ModelName);

		return ((result1 != 0) ? 1 : 0);
}

int sceCdRM(char *ModelName, unsigned int *stat)
{
		unsigned char rdata[9] __attribute__((aligned(64)));
		unsigned char rdata2[9] __attribute__((aligned(64)));
		unsigned char sdata;
		int result1, result2;

		sdata = 0;
		result1 = sceCdApplySCmd(0x17, &sdata, 1, rdata);

		*stat = rdata[0];

		memcpy(ModelName, &rdata[1], 8);

		sdata = 8;
		result2 = sceCdApplySCmd(0x17, &sdata, 1, rdata2);

		*stat |= rdata2[0];

		memcpy(&ModelName[8], &rdata2[1], 8);

		return ((result1 != 0 && result2 != 0) ? 1 : 0);
}

int ReadModelName_CUSTOM(char *ConsoleROMVER, char *name)
{
		int result;
		u32 stat;

		if (name == NULL)
				return -1;
		/*  This function is a hybrid between the late ROM browser program and the HDD Browser.
			In v2.20, there was only a simple null-terminate before calling sceCdRM(), as below.
			However, this does not support the early PlayStation 2 models.
			In the HDD Browser, the model name buffer was a global instead of an argument.    */
		memset(name, 0, MODEL_NAME_MAX_LEN);

		/*      Invoking the "Read model" command on the first SCPH-10000 seems to return an error
		   code, but it seems to function on my SCPH-15000...although no valid name is returned! In
		   the HDD OSD, "SCPH-10000" is returned when the ROM v1.00 is detected (It checks
		   rom0:ROMVER). It attempts to read the model name from the ROM OSDSYS program, when ROM
		   v1.01 (late SCPH-10000 and all SCPH-15000 models) is detected.

				The model name was originally hardcoded into the OSDSYS. The MECHACON EEPROM did not
		   have the model name recorded in it.

				Oddly, the console models that come with v1.01, like the SCPH-15000 and DTL-H10000,
				will always be identified as "SCPH-10000" by their ROM OSDSYS programs.
		*/

		if (ConsoleROMVER[0] == '0' && ConsoleROMVER[1] == '1' && ConsoleROMVER[2] == '0') {
				if (ConsoleROMVER[3] == '0') // For ROM v1.00 (Early SCPH-10000 units).
						name = "SCPH-10000";
				else { // For ROM v1.01 (Late SCPH-10000, and all SCPH-15000 units).
						int fd;
						if ((fd = open("rom0:OSDSYS", O_RDONLY)) >=
							0) { // The model name is located at this address.
								lseek(fd, 0x8C808, SEEK_SET);
								read(fd, name, MODEL_NAME_MAX_LEN);
								close(fd);
						}
				}

				return 0; // Original returned -1
		} else {
				if ((result = sceCdRM_CUSTOM(name, &stat)) == 1) { // Command issued successfully.
						if (stat & 0x80) {						   // error bit
								strcpy(name, "Unknown");
								return -2;
						}
						if (strlen(name) < 1)
								strcpy(name, "Unknown");
						return 0; // Original returned -1
				} else {
						strcpy(name, "Unknown");
						return -2;
				}
		}
}

int ReadModelName(char *ConsoleROMVER, char *name)
{
		int result;
		u32 stat;

		if (name == NULL)
				return -1;

		memset(name, 0, MODEL_NAME_MAX_LEN);

		if (ConsoleROMVER[0] == '0' && ConsoleROMVER[1] == '1' && ConsoleROMVER[2] == '0') {
				if (ConsoleROMVER[3] == '0')
						strcpy(name, "SCPH-10000");
				else {
						int fd;
						if ((fd = open("rom0:OSDSYS", O_RDONLY)) >= 0) {
								lseek(fd, 0x8C808, SEEK_SET);
								read(fd, name, MODEL_NAME_MAX_LEN);
								close(fd);
						} else
								strcpy(name, "Unknown");
				}
				return 0;
		}

		if ((result = sceCdRM(name, &stat)) == 1) {
				if (stat & 0x80)
						return -2;
				if ((stat & 0x40) || name[0] == '\0')
						strcpy(name, "Unknown");
				return 0;
		}

		return -2;
}

int ReadConsoleInfo(char *romver, char *buffer, size_t dst_size)
{

		char *region = "Unknown";
		char *type = "";

		if (buffer == NULL || dst_size == 0)
				return 0;

		if (strlen(romver) < 6) {
				buffer[0] = '\0'; // Puffer sicher leeren
				return 0;
		}

		// Einfache Erkennung der Region
		switch (romver[4]) {

		case 'E':
				region = "Europa (PAL)";
				break;
		case 'A':
				region = "USA (NTSC-U)";
				break;
		case 'J':
				region = "Japan (NTSC-J)";
				break;
		case 'H':
				region = "Asia";
				break;
		default:
				region = "Unknown";
				break;
		}

		// Erkennung des Typs
		if (romver[5] == 'D') {
				type = "Developer";
		} else {
				type = "Retail";
		}

		snprintf(buffer, dst_size, "Bios V%c%c.%c%c %s %s", romver[0], romver[1], romver[2],
				 romver[3], // Version als Zeichen
				 region, type);

		return 1;
}