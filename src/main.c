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
 *
 * Credits:
 * Development, Testing:
 *      HakuPS2, Anakin94
 *      AI was used for animation development and troubleshooting errors
 *
 * Built with PS2SDK v2.0.0 from ps2dev/ps2dev
 *      Licenced under Academic Free License version 2.0
 *
 * Built with gsKit from ps2dev/gsKit
 *      Licenced under Academic Free License version 2.0
 *            
 * Adapted Code from
 * 	ps2homebrew/OSD-Initialization-Libraries
 *      Licenced under GPL-3.0
 *  	Adapted functions: ReadModelName, sceCdRM
 *		
 *	ps2homebrew/Open-PS2-Loader,
 *      Licensed under the Academic Free License version 3.0
 *
 *		Adapted code from opl-tester-iso v0.5
 *		Adapted function to list iop modules
 *		Adapted cdvd streaming and file access code
 *
 *	israpps/wLaunchELF_ISR  forked from wLaunchELF
 *      Licensed under the Academic Free License  v. 2.0
 *		adapted code to shutdown resources safely
 *
 *
 */
 
 
// newlib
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
#include <errno.h>
#include <math.h>

// ps2sdk
#include <osd_config.h>

#include <iopheap.h>
#include <loadfile.h>
#include <libcdvd.h>
#include <tamtypes.h>
#include <rom0_info.h>
#include <sys/ioctl.h> 
#include <dmaKit.h>

#include <debug.h>

#include <sbv_patches.h>
#include <libpwroff.h>

#include <usbhdfsd-common.h>

// for fileXioDevctl(), we still need filexio
#define NEWLIB_PORT_AWARE 2
#include <fileXio_rpc.h>
#include <io_common.h>
#include <hdd-ioctl.h>



//common definitions
#include "common.h"

#include "ee_rpc.h"

// ReadModelName function
#include "modelname.h"

/* Banner drawing*/
#include "prog_logo.h" 
#include "ui_graphic.h"

// Overwrite unused functions
void _ps2sdk_timezone_update() {}



/* Build info */

#include "version.h"

#define creditsLines 14
char *creditsText[creditsLines] = {"Licensed under the AFL v. 3.0",
                                   "Development / Testing",
								   "   by HakuPS2, Anakin94",
								   "   usage of AI advice & code samples",
								   "based on:",
								   "   ps2dev/ps2sdk v2.0.0",
								   "   ps2dev/gskit ",
								   "adapted code from:",
								   "   ps2homebrew/",
								   "        Open-PS2-Loader",
								   "   ps2homebrew/",
								   "        OSD-Initialization-Libraries",
								   "   israapps/",
								   "        wLaunchELF_ISR"};

#define VERSION_NUMBER "v0.2.5"

#if DEBUG
#define VERSION VERSION_NUMBER "-debug"
#else
#define VERSION VERSION_NUMBER
#endif





/* Main parameters */

#define SECTOR_SIZE 2048

// 64K Read Buffer
#define BUFFER_SEQ_SIZE (64 * 1024)

// Setup Limit number of Access, -1 =  Read whole Filesize
#define NUM_ACCESS_RAND 30
#define NUM_ACCESS_SEQ -1



sceCdCLOCK myclock;

const char *ani_str = "/-\\|";
unsigned int ani_str_pos = 0;




void *timecodeFilename()
{
		char timeCode[32];
		snprintf(timeCode, sizeof(timeCode), "%02d-%02d-%02d_%02d-%02d", btoi(myclock.year) % 100,
				 btoi(myclock.month), btoi(myclock.day), btoi(myclock.hour), btoi(myclock.minute));
		static char filename[64] = "";
		snprintf(filename, sizeof(filename), "log_%s.txt", timeCode);
		return filename;
}

void animate_char(bool running)
{

		if (!running) {
				scr_clearCols(18, 38 * 9, LOG_COLS_VISIBLE);
				return;
		}

		ani_str_pos++;
		if (ani_str_pos >= strlen(ani_str))
				ani_str_pos = 0;

		for (int i = 0; i < 5; i++) {
				scr_putchar(20 * 8 + 8 * i, 38 * 9, COLOR_SEEK, ani_str[ani_str_pos]);
		}
}




// IOP MODULE LIST
#include <smem.h>
#include <smod.h>

#define IOP_MODULES_BUFFER_LEN 128
#define IOP_MODULES_ENTRY_LEN 32

static char iopModuleList[IOP_MODULES_BUFFER_LEN][IOP_MODULES_ENTRY_LEN];

// Adapted from opl-tester original print_iop_modules()
void getIopModuleList(bool debug_log)
{
		smod_mod_info_t info;
		smod_mod_info_t *curr = NULL;
		int rv = -1;

		u32 txtsz_total = 0;
		u32 dtasz_total = 0;
		u32 bsssz_total = 0;

		memset(iopModuleList, 0, sizeof iopModuleList);
		int num_modules = 0;
		if (debug_log) {
				DEBUG_LOG("List loaded IOP modules:");
		}
		while ((rv = smod_get_next_mod(curr, &info)) != 0) {
				// copy from iop address range to ee buffer
				smem_read(info.name, iopModuleList[num_modules], IOP_MODULES_ENTRY_LEN - 1);
				iopModuleList[num_modules][IOP_MODULES_ENTRY_LEN - 1] = 0;
				curr = &info;

				txtsz_total += info.text_size;
				dtasz_total += info.data_size;
				bsssz_total += info.bss_size;

				// to lower

				for (size_t j = 0; iopModuleList[num_modules][j] != '\0'; ++j) {
						iopModuleList[num_modules][j] =
							(char)tolower((unsigned char)iopModuleList[num_modules][j]);
				}

				if (debug_log) {
						DEBUG_LOG(" %s ", iopModuleList[num_modules]);
						DEBUG_LOG(" %6d TEXT | %6d DATA | %6d BSS", info.text_size, info.data_size,
								  info.bss_size);
				}

				num_modules++;
		}
		if (debug_log) {
				DEBUG_LOG("Total %2d modules:", num_modules);
				DEBUG_LOG(" %6d TEXT | %6d DATA | %6d BSS", txtsz_total, dtasz_total, bsssz_total);
		}
}

bool strCmpIopModuleList(const char *searchStr, size_t *index)
{

		for (size_t i = 0; i < IOP_MODULES_BUFFER_LEN; ++i) {
				if (strstr(iopModuleList[i], searchStr) != NULL) {
						*index = i;
						return true;
				}
		}

		return false;
}

bool checkModuleLoaded(const char *search)
{
		size_t index;
		if (strCmpIopModuleList(search, &index)) {
				DEBUG_LOG2("Module %s found (%s).", search, iopModuleList[index]);
				return true;
		}
		return false;
}

bool checkModuleLoadedQuiet(const char *search)
{
		size_t index;
		if (strCmpIopModuleList(search, &index)) {
				printf("Found module matching -%s- \n", search);
				return true;
		}
		printf("No module loaded matching -%s- \n", search);
		return false;
}

const char *guessSearchStrings[7] = {"usbmass", "ata", "mx4sio", "smb", "tcp", "udpfs", "udpbd"};

void guessLaunchMethod(char *guess, size_t guessSize)
{
		size_t found = 0;
		const char *match = "\0";

		for (size_t i = 0; i < 7; i++) {
				if (checkModuleLoadedQuiet(guessSearchStrings[i])) {
						match = guessSearchStrings[i];
						found++;
				}
		}

		const char *result;
		if (found == 0)
				result = "Disc";
		else if (found > 1)
				result = "Unknown";
		else
				result = match;

		// fix naming

		if (strcmp(match, "ata") == 0) {
				result = "HDD (internal)";
		} else if (strcmp(match, "tcp") == 0) {
				result = "SMB";
		}

		snprintf(guess, guessSize, "%s", result);
}


/* USB Support */

static bool massAvailable(bool verbose)
{

		char path[16];
		DIR *dir;
		int tries = 0;

		SifInitRpc(0);

		for (int i = -1; i < 2; i++) {
				if (i < 0)
						sprintf(path, "mass:/");
				else
						sprintf(path, "mass%d:/", i);

				while (1) {
						dir = opendir(path);
						if (dir != NULL) {
								if (verbose)
										scr_logf("Mass device %s accessible.", path);
								closedir(dir);
								return true; // we can access path
						}

						sleep_ms(300);
						tries++;

						if (tries > 2)
								break;
				}
		}
		if (verbose)
				scr_logf("No mass devices available...");
		else
				DEBUG_LOG("No mass devices available...");
		return false;
}

static bool deviceAvailable(char *devName)
{

		char path[16];
		DIR *dir;
		int tries = 0;

		SifInitRpc(0);

		sprintf(path, "%s:/", devName);

		bool ret = false;

		while (1) {
				dir = opendir(path);
				if (dir != NULL) {
						DEBUG_LOG2("Device %s available...", devName);
						closedir(dir);
						ret = true;
						break;
				}

				sleep_ms(200);
				tries++;

				if (tries > 2) {
						DEBUG_LOG2("No device %s available...", devName);
						printf("No device %s available...\n", devName);
						break;
				}
		}
		return ret;
}

bool closeResourcesSafely()
{
		//  Close resources safely
		// Adapted from wlaunch_elf isr
		
		getIopModuleList(false);

		if (!checkModuleLoadedQuiet("iox")) {
				printf("FileXio module not loaded.\n");
				return false;
		}
        
        
        // check dev9 (network adapter and expansion bay)
		if (checkModuleLoadedQuiet("dev9")) {
				/* Close all files */
				if (deviceAvailable("pfs")) {
						fileXioDevctl("pfs:", PDIOC_CLOSEALL, NULL, 0, NULL, 0);
						fileXioSync("pfs:", FXIO_WAIT);
				}
				if (deviceAvailable("dvr_pfs")) {
						fileXioDevctl("dvr_pfs:", PDIOC_CLOSEALL, NULL, 0, NULL, 0);
						fileXioSync("dvr_pfs:", FXIO_WAIT);
				}

				/* Switch off DEV9 */
				int tries = 0;
				if (deviceAvailable("hdd0")) {
						fileXioDevctl("hdd0:", PDIOC_CLOSEALL, NULL, 0, NULL, 0);
						fileXioDevctl("hdd0:", HDIOC_IDLEIMM, NULL, 0, NULL, 0);
				}
				if (deviceAvailable("hdd1")) {
						fileXioDevctl("hdd1:", PDIOC_CLOSEALL, NULL, 0, NULL, 0);
						fileXioDevctl("hdd1:", HDIOC_IDLEIMM, NULL, 0, NULL, 0);
				}
				while (fileXioDevctl("dev9x:", DDIOC_OFF, NULL, 0, NULL, 0) < 0) {
						tries++;
						if (tries > 3)
								break;
						sleep_ms(1000);
				};
		}
        
        
        // check mass devices
		if (deviceAvailable("mass")) {
				// Error, is freezing ee?
				fileXioDevctl("mass:", PDIOC_CLOSEALL, NULL, 0, NULL, 0);
				fileXioDevctl("mass:", USBMASS_DEVCTL_STOP_ALL, NULL, 0, NULL, 0);
		}

		fileXioExit();

		return true;
}




int SifLoadModuleFromDevice(char* mName, char *dev, char *path) {
	int moduleID = 0;
	if (!checkModuleLoadedQuiet(mName)) {
		char fullpath[32];
		snprintf(fullpath, sizeof(fullpath), "%s:%s", dev, path);
		moduleID = SifLoadModule(fullpath, 0, NULL);
		while (!SifIopSync()) { }
	}
	
	return moduleID;
}
char discDevice[16] = "cdrom0";


static bool usbDriverLoaded = false;
static int load_usb_driver()
{

		// Check if we already can access usb block devices ??
		if (massAvailable(false))
				return 0;

		// refresh
		getIopModuleList(false);

		if (usbDriverLoaded) {
				DEBUG_LOG("USB drivers already loaded once.");
				return 0;
		} else if (checkModuleLoadedQuiet("usbmass")) {
				DEBUG_LOG("Active usb environment detected. Reject.");
				return 0;
		}

		// new usb driver stack from ps2sdk, supports fat32, exfat
		if (load_irx("cdrom0:\\BDM.IRX;1") < 0)
				return 1;

		if (load_irx("cdrom0:\\BDMFSFAT.IRX;1") < 0)
				return 1;

		if (load_irx("cdrom0:\\USBD.IRX;1") < 0)
				return 1;

		if (load_irx("cdrom0:\\USBMASS.IRX;1") < 0)
				return 1;

		/*
		// LEGACY DRIVERS fat32 only
		DEBUG_LOG("Loading Legacy USB Drivers (FAT32)...");

		if (load_irx("cdrom0:\\USBD.IRX;1") < 0)
				return 1;
		if (load_irx("cdrom0:\\USBHDFSD.IRX;1") < 0)
				return 1;


		*/

		usbDriverLoaded = true;
		sleep_ms(3000);
		return 0;
}


static char iop_info_string[32];
unsigned int iop_info_value = 0;
#define IOP_RAM (2 * 1024 * 1024)
#define IOP_INFO_X 10
#define IOP_INFO_Y (46 * 9)
void print_iop_info()
{

		if (iopMonitorLoaded)
				update_iop_metrics(1);

		scr_putStringColor(IOP_INFO_X, IOP_INFO_Y, "IOP Monitor (experimental):", COLOR_MAIN);

		// PRINT IOP RAM USAGE
		iop_info_value = cached_metrics.free_ram; // free ram in bytes
		if (iop_info_value <= IOP_RAM)
				snprintf(iop_info_string, sizeof iop_info_string, "IOP RAM Used : %5.0f%%",
						 100.0 * (double)(IOP_RAM - iop_info_value) / (double)IOP_RAM);
		else
				snprintf(iop_info_string, sizeof iop_info_string, "IOP RAM Used : Error %d",
						 (int)iop_info_value);

		scr_putStringColor(IOP_INFO_X, IOP_INFO_Y + 10, iop_info_string, COLOR_MAIN);

		// PRINT IOP PROC LOAD
		iop_info_value = cached_metrics.proc_usage; // (1..100 %)
		// printf("EE received IOP Load %d %%\n", iop_info_value);
		snprintf(iop_info_string, sizeof iop_info_string, "IOP PROC Load: %5d%%",
				 (int)iop_info_value);

		scr_putStringColor(IOP_INFO_X, IOP_INFO_Y + 20, iop_info_string, COLOR_MAIN);

		scr_clearCols(IOP_INFO_X + (24 * 8), IOP_INFO_Y + 20, 10);
		for (size_t i = 0; i < iop_info_value / 10; i++) {
				scr_putStringColor(IOP_INFO_X + (24 + i) * 8, IOP_INFO_Y + 20, "|", COLOR_MAIN);
		}
}

// Init Pad
#include <libpad.h>
#define PAD_PORT 0
#define PAD_SLOT 0

#define PAD_ALL 1234

static char padBuf[256] __attribute__((aligned(64)));
static u16 old_pad = 0xFFFF;

static int initController(void)
{
		int result;
		int ret = 0;
		if (!checkModuleLoadedQuiet("sio2man")) {
		    ret = SifLoadModule("rom0:SIO2MAN", 0, NULL);
		    while (!SifIopSync()) { }
		}
		
		if (ret < 0) {
				printf("sifLoadModule SIO2MAN failed: %d", ret);
				//SleepThread();
		}
		
		ret=0;
		if (!checkModuleLoadedQuiet("padman")) {
		    ret = SifLoadModule("rom0:PADMAN", 0, NULL);
		    while (!SifIopSync()) { }
		}
		
		if (ret < 0) {
				printf("sifLoadModule PADMAN failed: %d", ret);
				//SleepThread();
		}

		SifInitRpc(0);

		if (!padInit(0)) {
				printf("padInit failed");
				return 0;
		}

		result = padPortOpen(PAD_PORT, PAD_SLOT, padBuf);

		if (!result) {
				printf("padPortOpen failed");
				return 0;
		}
		sleep_ms(300);
		return 0;
}

// End Pad

int blockSizesRAND[] = {64,
						// 512,
						1024, 2048, 4096, 65536};

int blockSizesSEQ[] = {
	// 64,
	// 512,
	2048, 4096, 65536};

static unsigned int random_offset(unsigned int fileSize, unsigned int blockSize)
{
		unsigned int maxOffset;

		/*
		 * Der Offset wird so gewählt, dass der gesamte Block
		 * noch innerhalb der Datei liegt.
		 */
		maxOffset = fileSize - blockSize;

		/*
		 * Auf Blockgrenzen ausrichten.
		 */
		maxOffset /= blockSize;

		return (rand() % (maxOffset + 1)) * blockSize;
}

void init_gs()
{

		/*     * Create the gsKit graphics context.     */
		gsGlobal = gsKit_init_global();

		/*     * Select the video mode.
		 * gsKit_check_rom() detects PAL or NTSC.     */
		gsGlobal->Mode = gsKit_check_rom();

		if (gsGlobal->Mode == GS_MODE_PAL)
				gsGlobal->Height = 512;
		else
				gsGlobal->Height = 448;

		// gsGlobal->Interlace = GS_NONINTERLACED;
		gsGlobal->DoubleBuffering = 0; // only one framebuffer to draw on, no flipping

		/*     * Initialize the GIF DMA channel.     */
		dmaKit_init(D_CTRL_RELE_OFF, D_CTRL_MFD_OFF, D_CTRL_STS_UNSPEC, D_CTRL_STD_OFF,
					D_CTRL_RCYC_8, 1 << DMA_CHANNEL_GIF);
		dmaKit_chan_init(DMA_CHANNEL_GIF);

		/*     * Initialize the screen and drawing environment.     */

		gsKit_init_screen(gsGlobal);
		gsKit_mode_switch(gsGlobal, GS_ONESHOT);
		gsKit_set_test(gsGlobal, GS_ATEST_OFF);
		gsKit_set_test(gsGlobal, GS_ZTEST_OFF);
		gsGlobal->PrimAlphaEnable = GS_SETTING_ON;
		gsKit_set_primalpha(gsGlobal, GS_SETREG_ALPHA(0, 1, 0, 1, 0), 0);

		/// Reset specified drawqueue to it's initial state (Useful for clearing th>
		// void gsKit_queue_reset(GSQUEUE *Queue);
		/* gsGlobal->
		GSQUEUE *CurQueue;   ///< Draw Queue (Current)
		GSQUEUE *Per_Queue;  ///< Draw Queue (Persistent)
		GSQUEUE *Os_Queue;   ///< Draw Queue (Oneshot)

		*/
		// gsKit_queue_reset(gsGlobal->Per_Queue);

		//-------------------------------------
}








bool benchStarted = false;

// Buffer global definitions
// Align to 64bytes for optimal disc read/writes
#define STREAMBUFFER_SIZE 64 // number of sectors in buffer
#define STREAMBUFFER_NUM_RINGS 4

char *buffer __attribute__((aligned(64)));
void *iopStBuffer __attribute__((aligned(64)));
void *cdBuffer __attribute__((aligned(64)));

benchResult_t benchmarkPass(char *path, int blockSize, int maxCycles, bool random)
{
		clock_t startTime;
		clock_t endTime;
		double elapsedMilliseconds;

		int bytesRead = 0;
		int totalBytes = 0;
		char filename[100] = "";
		off_t filesize;

		int sync_result;
		sceCdlFILE cdfile;
		sceCdRMode mode;

		mode.trycount = 3;
		mode.datapattern = SCECdSecS2048;
		mode.pad = 0;
		if (rmode == MODE_CDVD_NONSTR) {
				mode.spindlctrl = SCECdSpinNom; // Non-streaming
												// sceCdSetEEReadMode(SCECdNoWriteBackDCache);

		} else {
				mode.spindlctrl = SCECdSpinStm; // streaming
		}

		int init_mode = SCECdINIT;
		unsigned int cdError = 0;

		int fd = 0;

		if (blockSize == -1) {
				blockSize = BUFFER_SEQ_SIZE;
		}

		// init randomizer
		if (random == true) {
				srand(blockSize + (unsigned int)myclock.second);
		}

		benchResult_t result;
		result.num_cycles = -1; // init value for error detection
		result.error = false;

		int recordCycles = sizeof(result.seektimes) / sizeof(result.seektimes[0]) - 1;
		if (maxCycles > 0 && maxCycles < recordCycles) {
				recordCycles = maxCycles;
		}

		clock_t cycleStart[recordCycles + 1];
		clock_t cycleSeekEnd[recordCycles + 1];
		clock_t cycleReadEnd[recordCycles + 1];

		clock_t compensateStart, compensateEnd;

		if (rmode == MODE_CDVD_STREAMING || rmode == MODE_CDVD_NONSTR) {

				strcat(filename, path);
				if (!benchStarted) {
						DEBUG_LOG2("sceCdInit -> %d", sceCdInit(init_mode));
						DEBUG_LOG2("disk type = %d, drive status = %d", sceCdGetDiskType(),
								   sceCdStatus());
						sceCdMmode(SCECdPS2DVD);
				}

				if (!sceCdSearchFile(&cdfile, filename)) {
						scr_logf("Error: File not found: %s\n", filename);
						result.error = true;
						return result;
				}

				// int sectors = (cdfile.size + 2047) / 2048;
				filesize = cdfile.size;

				if (blockSize < SECTOR_SIZE) {
						scr_logf("Error: Blocksize is smaller than disc sector size!");
						result.error = true;
						return result;
				}

		} else {
				// Open File
				strcpy(filename, "cdrom0:");
				strcat(filename, path);
				while (!SifIopSync()) {
				}

				fd = open(filename, O_RDONLY);

				if (fd < 0) {
						scr_logf("Error opening file %s.", filename);
						result.error = true;

						int err = errno; // Save it immediately
						scr_logf("open failed: errno=%d (%s)", filename, err, strerror(err));
						perror("open");

						return result;
				}

				// Find out about file size of data file

				lseek(fd, 0, SEEK_CUR);
				filesize = lseek(fd, 0, SEEK_END);
		}

		if (!benchStarted)
				scr_logf("Access %s (%d %s) ", filename, (int)(filesize / multipl), kbunit);

		print_iop_info();
		benchStarted = true;
		unsigned int sec_count = blockSize / SECTOR_SIZE;
		unsigned int offset = 0;

		int cycle = 0;
		result.random = random;
		result.blocksize = blockSize;
		result.num_cycles = 0;

		startTime = clock();
		while (1) {

				cycle++;

				if (random == true) {
						offset = random_offset(filesize, blockSize);
				}

				if (cycle <= recordCycles) {
						cycleStart[cycle] = clock();
				}

				if (rmode == MODE_FILEIO && cycle == 1) {
						// Seek to beginning and include in time measurement
						lseek(fd, 0, SEEK_SET);
				} else if (rmode == MODE_FILEIO && random == true) {
						if (lseek(fd, offset, SEEK_SET) < 0) {
								scr_logf("Seek-Error at offset %u.", offset);
								result.error = true;
								break;
						}
				}

				if (rmode == MODE_CDVD_STREAMING && cycle == 1) {
						// - Start streaming
						/* Bei der Funktion sceCdStInit(ObjectSectors, NumberOfBuffers,
						BufferAddress) teilen sich die Parameter wie folgt auf: • Der erste
						Parameter (64) bestimmt die Gesamtgröße des Puffers in Sektoren. Bei 64
						Sektoren ist der Puffer insgesamt 64 × 2048 Bytes = 128 KB groß. • Der
						zweite Parameter (4) bestimmt, in wie viele Segmente (Ringe) dieser
						128-KB-Puffer unterteilt wird. Jedes Segment ist hier also 32 KB groß (128
						KB / 4).
						*/

						DEBUG_LOG2("Init IOP buffer: %d KB with %d banks.",
								   STREAMBUFFER_SIZE * SECTOR_SIZE / 1024, STREAMBUFFER_NUM_RINGS);
						sceCdStInit(STREAMBUFFER_SIZE, STREAMBUFFER_NUM_RINGS, iopStBuffer);
						int res = sceCdStStart(cdfile.lsn, &mode);
						if (res < 0) {
								scr_logf("Stream-Error, sceCdStStart=%i", res);
								result.error = true;
								break;
						}
						DEBUG_LOG("Start streaming data...");

						// Seek to beginning and include in time measurement
						// scr_logf("DISC Seek to sector lsn=%u.", offset/blockSize);
						sceCdStSeek(cdfile.lsn + (offset / SECTOR_SIZE));
				} else if (rmode == MODE_CDVD_STREAMING && random == true) {
						if (sceCdStSeek(cdfile.lsn + (offset / SECTOR_SIZE)) != 1) {
								scr_logf("DISC Seek-Error ls_offset=%u.", offset / SECTOR_SIZE);
								result.error = true;
								break;
						}
				}

				if (rmode == MODE_CDVD_NONSTR && cycle == 1) {
						// sceCdInit(64, 4, iopStBuffer);
						//  Seek to beginning and include in time measurement
						//  scr_logf("DISC Seek to sector lsn=%u.", offset/blockSize);
						sceCdSeek(cdfile.lsn + (offset / SECTOR_SIZE));
				} else if (rmode == MODE_CDVD_NONSTR && random == true) {
						if (sceCdSeek(cdfile.lsn + (offset / SECTOR_SIZE)) != 1) {
								scr_logf("DISC Seek-Error ls_offset=%u.", offset / SECTOR_SIZE);
								result.error = true;
								break;
						}
				}

				//  sceCdSync(0) is blocking ee until completed sync (wanted behavior)
				if ((rmode == MODE_CDVD_STREAMING || rmode == MODE_CDVD_NONSTR) &&
					(sync_result = sceCdSync(0)) != 0) {
						scr_logf("sceCdSync -> %d, sceCdGetError -> 0x%02x\n", sync_result,
								 sceCdGetError());
						result.error = true;
				}

				// Stopwatch seek end
				if (cycle <= recordCycles) {
						cycleSeekEnd[cycle] = clock();
				}

				if (rmode == MODE_CDVD_STREAMING) {
						int sectors = sceCdStRead(sec_count, cdBuffer, STMBLK, &cdError);
						//   Stream without blocking.	STMNBLK = 0
						// 	with blocking ee 	STMBLK = 1
						// sync_result = sceCdSync(0);
						bytesRead = sectors * SECTOR_SIZE;

				} else if (rmode == MODE_CDVD_NONSTR) {
						sceCdRead(cdfile.lsn + (offset / SECTOR_SIZE), sec_count, cdBuffer, &mode);
						bytesRead = sec_count * SECTOR_SIZE;
						offset += blockSize;

				} else {

						bytesRead = read(fd, buffer, blockSize);
				}

				if (rmode == MODE_CDVD_NONSTR) {
						if ((sync_result = sceCdSync(0)) != 0) {
								scr_logf("sceCdSync -> %d, sceCdGetError -> 0x%02x\n", sync_result,
										 sceCdGetError());
								result.error = true;
						}
						FlushCache(0);
				}

				/*
				//wait with stat till streaming is complete
				if(rmode == MODE_CDVD_STREAMING) {
					while (sceCdStStat() < sec_count) {

						// Prüfen, ob ein kritischer Hardware-Fehler aufgetreten ist (z.B. Disc
				zerkratzt) if (sceCdGetError() != SCECdErNO) { scr_logf("Fehler beim
				Stream-Block-Lesen!\n"); break;
						}

						// Die CPU entlasten, während die Hardware per DMA schreibt.
						// Optimal für Homebrew: Auf das nächste Grafik-Frame warten.
						gsKit_vsync_wait();
					}

				}

				*/
				/*
				//  sceCdSync(0) is blocking ee until completed sync (wanted behavior)
				if (rmode == MODE_CDVD_STREAMING && (sync_result = sceCdSync(0)) != 0 ) {
					scr_printf("sceCdSync -> %d, sceCdGetError -> 0x%02x\n",           sync_result,
				sceCdGetError());

				}

				*/

				// Stopwatch read end
				if (cycle <= recordCycles) {
						cycleReadEnd[cycle] = clock();
				}

				totalBytes += bytesRead;

				if (bytesRead < 0) {
						int err = errno; // Save it immediately
						scr_logf("Reading data failure. errno=%d (%s)", err, strerror(err));
						perror("read");

						/* error strings:

						ENOENT — no such file or directory
						EACCES — permission denied
						EBADF — invalid file descriptor
						EISDIR — is a directory
						ENOSPC — no space left on device
						EIO — input/output error
						ENOMEM — not enough memory
						ENFILE — system-wide file table full
						*/

						result.error = true;
						break;
				}

				if (bytesRead == 0 || totalBytes >= filesize) // EOF
						break;

				if (cycle >= maxCycles && maxCycles > 0) // Limit read cycles
						break;

				compensateStart = clock();

				/*
				if (cycle % 10 == 0) {
						animate_char(true);
				}
				*/
				if (cycle % recordCycles == 0) {
						print_iop_info();
				}

				compensateEnd = clock();
				startTime += (compensateEnd - compensateStart);
		}
		endTime = clock();

		if (rmode == MODE_FILEIO) {
				int res = close(fd);

				// Error handling closing file
				fd = -1;
				if (res < 0) {
						int err = errno;
						scr_logf("Close failed: errno=%d (%s)", err, strerror(err));
						perror("close");
				}
		}

		if (rmode == MODE_CDVD_STREAMING) {
				sceCdStStop();
		}

		// Delete Animation
		animate_char(false);

		// Do math on results
		result.num_cycles = cycle;

		bytesRead = totalBytes;

		result.totalBytesRead = totalBytes;
		elapsedMilliseconds = ((double)(endTime - startTime) / CLOCKS_PER_SEC) * 1000.0;

		if (result.error == true)
				return result;

		double cycleTime, sumSpeeds = 0, sumSeektimes = 0;
		int i;

		result.max_seektime_ms = 0.0; // init
		result.max_speed_kbps = 0.0;
		for (i = 1; i <= recordCycles; i++) {
				result.seektimes[i] =
					((double)(cycleSeekEnd[i] - cycleStart[i]) / CLOCKS_PER_SEC) * 1000.0;

				cycleTime = ((double)(cycleReadEnd[i] - cycleStart[i]) / CLOCKS_PER_SEC) * 1000.0;
				result.blockspeeds[i] = ((double)blockSize / multipl) / (cycleTime / 1000.0);
				sumSpeeds += result.blockspeeds[i];
				sumSeektimes += result.seektimes[i];

				result.max_seektime_ms = max(result.max_seektime_ms, result.seektimes[i]);
				result.max_speed_kbps = max(result.max_speed_kbps, result.blockspeeds[i]);
		}

		// Method 1 speed calculation (does not make a difference much?)
		// result.avg_speed_kbps=sumSpeeds/(double)result.num_cycles;
		// scr_logf("Speed %.2f", result.avg_speed_kbps);

		result.avg_seektime_ms = sumSeektimes / (double)recordCycles;

		if (elapsedMilliseconds > 0.0) {
				result.avg_speed_kbps =
					((double)totalBytes / multipl) / (elapsedMilliseconds / 1000.0);
		}

		return result;
}

// check to prevent double freeing
bool buffersAllocated = false;
void freeBuffers()
{
		if (buffersAllocated) {

				DEBUG_LOG("Freeing data buffers.");
				if (iopStBuffer != NULL) {
						DEBUG_LOG2("Freeing iopStBuffer(%p)", iopStBuffer);
						SifFreeIopHeap(iopStBuffer);
				}

				if (buffer != NULL) {
						DEBUG_LOG2("Freeing  buffer(%p)", buffer);
						free(buffer);
				}

				if (cdBuffer != NULL) {
						DEBUG_LOG2("Freeing  cdBuffer(%p)", cdBuffer);
						free(cdBuffer);
				}

				buffersAllocated = false;
		}
}

void allocBuffers()
{
		if (!buffersAllocated) {
				if (rmode == MODE_CDVD_STREAMING) {
						iopStBuffer = SifAllocIopHeap(STREAMBUFFER_SIZE * SECTOR_SIZE);
				}
				buffer = memalign(64, BUFFER_SEQ_SIZE);
				cdBuffer = memalign(64, BUFFER_SEQ_SIZE);

				if (buffer == NULL || cdBuffer == NULL ||
					((rmode == MODE_CDVD_STREAMING) && iopStBuffer == NULL)) {
						scr_logf("Error: Allocating buffers failed.");
						// Free Buffers to prevent memory leak when benchmark fails
						freeBuffers();
						scr_logf(">>> System will be put to sleep, please reboot.");
						// Put program to sleep to prevent unknown buffer state
						SleepThread();
				}

				InvalidDCache(buffer, buffer + sizeof(buffer));
				InvalidDCache(cdBuffer, cdBuffer + sizeof(cdBuffer));

				DEBUG_LOG2("Allocated iopStBuffer = %p", iopStBuffer);
				DEBUG_LOG2("Allocated buffer = %p", buffer);
				DEBUG_LOG2("Allocated cdBuffer = %p", cdBuffer);

				DEBUG_LOG("Allocated data buffers.");
				buffersAllocated = true;
		}
}

int num_result = 0;
bool plotIsDisplayed = false;
int runBenchmark(benchResult_t *result)
{

		scr_logf("------------------");
		scr_logf("Starting Benchmark...");
		scr_logf("Selected Data File: %s", dataLabel[datafile]);
		scr_logf("Selected Read Mode: %s", modeLabel[rmode]);
		num_result = 0;

		// Allocate Buffers once

		allocBuffers();

		// RANDOM READ TESTS
		char *prefix;
		char status_str[32];
		char bs_str[16];
		bool rand = true;
		int bs, num_access;

		int num_rand = sizeof(blockSizesRAND) / sizeof(blockSizesRAND[0]);
		int num_seq = sizeof(blockSizesSEQ) / sizeof(blockSizesSEQ[0]);

		for (int i = 0; i < num_rand + num_seq; i++) {
				if (i >= num_rand) {
						rand = false;
						bs = blockSizesSEQ[i - num_rand];
						prefix = "SEQ";
						num_access = NUM_ACCESS_SEQ;

				} else {
						rand = true;
						bs = blockSizesRAND[i];
						prefix = "RND";
						num_access = NUM_ACCESS_RAND;
				}

				if ((rmode == MODE_CDVD_STREAMING || rmode == MODE_CDVD_NONSTR) &&
					bs < SECTOR_SIZE) {
						continue;
				}

				if (bs < 1024) {
						snprintf(bs_str, sizeof(bs_str), "%3dB", bs);
				} else {
						snprintf(bs_str, sizeof(bs_str), "%3dK", bs / 1024);
				}

				snprintf(status_str, sizeof(status_str), "Reading...%s%s ", prefix, bs_str);

				scr_putStringColor(18, 38 * 9, status_str, COLOR_SEEK);

				result[num_result] = benchmarkPass(dataPath[datafile], bs, num_access, rand);

				if (result[num_result].num_cycles > 0 && result[num_result].error == false) {

						scr_logf(" %s %s ~%7.2f%s/s Seek ~%5.2fms", prefix, bs_str,
								 result[num_result].avg_speed_kbps, kbunit,
								 result[num_result].avg_seektime_ms);
						scr_logf("        Read %5d%s in %6d Cycles",
								 (int)(result[num_result].totalBytesRead / multipl), kbunit,
								 result[num_result].num_cycles);
						// line feed
						plotResult(gsGlobal, &result[num_result]);
						plotIsDisplayed = true;
						num_result++;
				}
				scr_logf("");
				print_iop_info();
		}

		scr_logf("Finished Read Tests.");
		benchStarted = false;

		if (num_result > 0)
				renderResultOverview(gsGlobal, result, num_result);

		// Free Buffers here to prevent memory leak when benchmark fails
		freeBuffers();

		return 0;
}

int orbRadiusSaved = 0;
bool orbRadiusOffsetActive = false;
unsigned int ani = 0;
u32 wait_one_pad_button()
{
		struct padButtonStatus buttons;
		u32 paddata;
		u32 new_pad;
		int ret;

		int ani_add = 1;
		int ani_x = 10;
		int ani_y = MAIN_MENU_Y - 2;
		char blink[] = {24, 25, '\0'};
		PS2ReadBenchmarkOrb_Reset();
		while (1) {
				do {
						ret = padGetState(PAD_PORT, PAD_SLOT);
						sleep_ms(10);
				} while ((ret != PAD_STATE_STABLE) && (ret != PAD_STATE_FINDCTP1));

				ret = padRead(PAD_PORT, PAD_SLOT, &buttons);

				if ((0xffff ^ buttons.btns) != 0) {
						break;
				}
				// Little animation
				if (ani >= 255)
						ani_add = -1;

				if (ani <= 0)
						ani_add = +1;

				ani += ani_add;

				if (ani % 16 == 0) {
						scr_putStringColor(ani_x, ani_y + (ani % 3) - 2, blink, COLOR_LIGHT);
						print_iop_info();

						// TEST TTYRPC
						/*
						ttyGet();
						if(strlen(rpc_data_bufferTTY) > 0)
							DEBUG_LOG("TTY: %s", rpc_data_bufferTTY);

						*/
				}

				// PS2ReadBenchmarkLogo_Animate(gsGlobal, 0, 0, 0);
				if (!plotIsDisplayed) {
						constexpr int orbRadiusOffset = 40;

						orbRadiusSaved = ani / 3;

						if (orbRadiusSaved > orbRadiusOffset)
								orbRadiusOffsetActive = true;
						else if (orbRadiusOffsetActive)
								orbRadiusSaved = orbRadiusOffset;

						PS2ReadBenchmarkOrb_Animate(gsGlobal, 500, 200, orbRadiusSaved);
				} else if (plotIsDisplayed) {
						PS2ReadBenchmarkOrb_Animate(gsGlobal, 600, 35, 20);
				}

				if (ani % 10 == 0) {
						PS2ReadBenchmarkLogo_Animate(gsGlobal, 0, 0, 1);
				}
		}

		scr_putStringColor(ani_x, ani_y, "  ", 0x00ff00);

		paddata = 0xffff ^ buttons.btns;

		// new_pad = paddata & ~old_pad;

		new_pad = paddata;

		old_pad = new_pad;

		// Change width
		if (new_pad & PAD_LEFT) {
				return PAD_LEFT;
		}
		if (new_pad & PAD_RIGHT) {
				return PAD_RIGHT;
		}
		if (new_pad & PAD_DOWN) {
				return PAD_DOWN;
		}
		if (new_pad & PAD_UP) {
				return PAD_UP;
		}
		if (new_pad & PAD_CROSS) {
				return PAD_CROSS;
		}
		if (new_pad & PAD_CIRCLE) {
				return PAD_CIRCLE;
		}
		if (new_pad & PAD_TRIANGLE) {
				return PAD_TRIANGLE;
		}
		if (new_pad & PAD_SQUARE) {
				return PAD_SQUARE;
		}
		if (new_pad & PAD_R1) {
				return PAD_R1;
		}
		if (new_pad & PAD_L1) {
				return PAD_L1;
		}
		if (new_pad & PAD_R2) {
				return PAD_R2;
		}
		if (new_pad & PAD_L2) {
				return PAD_L2;
		}
		if (new_pad & PAD_START) {
				return PAD_START;
		}
		if (new_pad & PAD_SELECT) {
				return PAD_SELECT;
		}

		return 0;
}

// WAITING CLOCKS to avoid double button registration, when not desired
#define BUTTON_WAIT_AGAIN 300000
int waitMessageChoice(char *message, u32 button1, u32 button2)
{
		gsKit_vsync_wait();
		gsKit_queue_exec(gsGlobal);

		u32 button;
		int y = MAIN_MENU_Y - 2;
		scr_clearString(28, y, message);
		scr_putStringColor(28, y, message, COLOR_LIGHT);

		static u32 lastButton = 0;
		static clock_t lastButtonClock = 0;

		while (1) {

				button = wait_one_pad_button();

				if (button != PAD_UP && button != PAD_DOWN) {
						if (button == lastButton && (clock() - lastButtonClock) < BUTTON_WAIT_AGAIN)
								continue;
				}

				if (button1 == PAD_ALL)
						break;

				if (button == button1 || button == button2)
						break;
		}
		lastButtonClock = clock();
		lastButton = button;
		scr_clearString(28, y, message);
		return button;
}

int saveLogToMass(char *filename)
{

		if (strlen(filename) < 1)
				filename = "ps2isobench.txt";

		scr_logf("Trying to save log to USB...");

		char path[256];

		int fd;

		for (int i = 0; i <= 2; i++) {
				snprintf(path, sizeof(path), "mass:/%s", filename);
				if (i > 0)
						snprintf(path, sizeof(path), "mass%d:/%s", i - 1, filename);

				fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0666);

				if (fd >= 0) {
						DEBUG_LOG("Success(%d) open(%s)", fd, path);
						break;
				} else {
						DEBUG_LOG2("Failed(%d) open(%s)", fd, path);
				}
		}

		if (fd < 0) {

				scr_logf("Error: Could not save log file to USB.");
				return -1;
		}

		int count = 0;
		int b = 0;
		char line[LOG_COLS];
		for (int i = 0; i < LOG_LINES; i++) {
				if (log_lines[i][0] == '\0') {
						continue;
				}
				animate_char(true);

				size_t len = strlen(log_lines[i]);
				if (len > LOG_COLS - 1) {
						len = LOG_COLS - 1;
				}

				memcpy(line, log_lines[i], LOG_COLS);
				line[LOG_COLS - 1] = '\0';

				// restore fast trim
				line[LOG_COLS_VISIBLE - 1] = line[LOG_COLS - 2];

				if (fd > 0) {
						b = write(fd, line, strlen(line));
						if (b > 0)
								count++;

						write(fd, "\n", 1);
				}
		}
		sprintf(line, "%s", "---------End of logfile---------\n\n");
		b = write(fd, line, strlen(line));

		if (fd > 0)
				close(fd);

		scr_logf("Log (%d lines) saved to %s ", count, path);
		return 0;
}

extern char _end; // Ende des Programmcodes / Anfang des Heaps
extern char _stack;

void print_total_ee_ram_stats()
{

		// is not working correctly..skip
		return;

		// uint32_t total_ram = 32 * 1024 * 1024; // 32 MB
		void *stack_pointer;

		// Aktuellen Stack-Pointer (sp Register) auslesen
		__asm__ __volatile__("move %0, $sp" : "=r"(stack_pointer));

		// _stack zeigt auf das obere Ende (Start) des Stacks
		uint32_t stack_base = (uint32_t)&_stack;
		uint32_t current_stack_used = stack_base - (uint32_t)stack_pointer;

		// 1. Programmspeicher (ELF Größe im RAM + Kernel-Offset)
		uint32_t program_and_kernel_size = (uint32_t)&_end;

		// 3. Heap-Größe (Hier deine bereits vorhandenen Heap-Funktionen nutzen)
		// Beispielhaft über die Standard-mallinfo(), passe dies an deine Heap-Bibliothek an:
		struct mallinfo mem_info = mallinfo();
		uint32_t heap_allocated = mem_info.uordblks; // Belegter Heap
		uint32_t heap_free = mem_info.fordblks;		 // Freier Heap
		uint32_t heap_total = heap_allocated + heap_free;

		// 4. Ungenutzter "Lücke"-Speicher (Zwischen Heap-Ende und Stack-Bottom)
		// Dieser Bereich steht dem Heap theoretisch noch zur Expansion zur Verfügung.
		uint32_t stack_bottom = (uint32_t)&_stack - current_stack_used;
		uint32_t current_heap_end = (uint32_t)&_end + heap_total;
		uint32_t unallocated_gap =
			(stack_bottom > current_heap_end) ? (stack_bottom - current_heap_end) : 0;

		// Zusammenfassung
		uint32_t total_used = program_and_kernel_size + heap_allocated + current_stack_used;
		uint32_t total_free = heap_free + unallocated_gap;
		DEBUG_LOG("Meminfo  EE:");
		DEBUG_LOG("         App & Kernel:   %7u KB", program_and_kernel_size / 1024);
		DEBUG_LOG("         Heap (Alloc):   %7u KB", heap_allocated / 1024);
		DEBUG_LOG("         Heap (Free):    %7u KB", heap_free / 1024);
		DEBUG_LOG("         Stack (Total):  %7u KB", current_stack_used / 1024);
		DEBUG_LOG("         Unallocated Ram:%7u KB", unallocated_gap / 1024);
		DEBUG_LOG("---------------------------------------");
		DEBUG_LOG("         Total used:     %7u KB / 32 MB", total_used / 1024);
		DEBUG_LOG("         Total free:     %7u KB", total_free / 1024);
}

int memory_log(void)
{
		update_iop_metrics(0);
		int memory_size = GetMemorySize();
		struct mallinfo info = mallinfo();

		if (debugLevel == 1) {
				DEBUG_LOG("Meminfo: EE HEAP/RAM  : %8d %%", info.arena * 100 / memory_size);
				DEBUG_LOG("         IOP RAM used : %8d %%",
						  100 - (int)(cached_metrics.free_ram * 100 / IOP_RAM));
		}

		if (debugLevel > 1) {

				// DEBUG_LOG("Meminfo: EE Memory    : %8d bytes", memory_size);
				// DEBUG_LOG("         EE Heap Total: %8d bytes", info.arena);
				// DEBUG_LOG("         EE Heap Free : %8d bytes", info.fordblks);
				// DEBUG_LOG("         EE Heap Alloc: %8d bytes", info.uordblks);
				DEBUG_LOG("Meminfo  IOP RAM Total: %8d bytes", IOP_RAM);
				DEBUG_LOG("         IOP RAM Free : %8d bytes", cached_metrics.free_ram);
				DEBUG_LOG("         IOP RAM Alloc: %8d bytes", IOP_RAM - cached_metrics.free_ram);
				print_total_ee_ram_stats();
		}
		return memory_size;
}

// Helper function to cache an IRX file from the ISO into EE RAM
void load_irx_to_ee_buffer(const char *path, void **buffer, int *size)
{
		FILE *f = fopen(path, "rb");
		if (!f) {
				DEBUG_LOG("Failed to open driver file: %s", path);
				return;
		}

		// Determine file size
		fseek(f, 0, SEEK_END);
		*size = ftell(f);
		fseek(f, 0, SEEK_SET);

		// Allocate memory in EE space (aligned to 64 bytes for DMA safety)
		*buffer = memalign(64, *size);
		if (!*buffer) {
				DEBUG_LOG("Failed to allocate EE memory for driver!");
				fclose(f);
				return;
		}

		// Read the file data directly into EE RAM
		fread(*buffer, 1, *size, f);
		fclose(f);
		DEBUG_LOG("Cached %s (%d bytes)", path, *size);
}

/*
#define REBOOTBYEE_CMD 0x80000003
typedef struct __attribute__((aligned(64))) {
	SifCmdHeader_t sif_header;  // Filled in by sceSifSendCmd()
	int arglen;
	int mode;
	char arg[80];
} RebootByEePacket;


void shutdownSequence_old()
{
		scr_logf("Exiting Program...");

		// use of poweroff.irx rpc shutdown instead


		SifExitIopHeap();
		SifLoadFileExit();
		SifExitRpc();

		SifInitRpc(0); // create stable state

		SifIopReset("", 0);	// reboot iop with standard config
		while(!SifIopSync()){} 	// wait for reboot

		SifInitRpc(0); // restart rpc services

		SifLoadFileInit();
		while(!SifIopSync()){}




		if (checkModuleLoadedQuiet("rebootbyee")) {  // RebootByEE if available
			static RebootByEePacket packet;

			const char *arg = "rom0:OSDSYS";

			memset(&packet, 0, sizeof(packet));
			packet.arglen = strlen(arg) + 1;  // Include '\0'
			packet.mode = 0;
			memcpy(packet.arg, arg, packet.arglen);

			sceSifSendCmd(REBOOTBYEE_CMD, &packet, sizeof(packet),
				  NULL, NULL, 0);

			while(!SifIopSync()){}

			sleep_ms(200);
		} else {// Return to OSDSYS / Browser

			LoadExecPS2("rom0:OSDSYS", 0, NULL);
		}
		// The reboot should take over





		return;
}
*/

bool saveLogAtShutdown = false; // init, is set to true, if usbmass module is found at launch
								// (indicates usb launch disc emulation running)
void shutdownSequence()
{

		if (saveLogAtShutdown) {
				clearMenu();
				scr_logf("Attempting to save log to mass device...");
				DEBUG_LOG2("Load USB modules to EE RAM...");

				// Global pointers and sizes to hold the drivers in EE RAM
				void *usbd_buffer = NULL;
				int usbd_size = 0;

				void *usb_mass_buffer = NULL;
				int usb_mass_size = 0;

				void *bdm_buffer = NULL;
				int bdm_size = 0;

				void *fatfs_buffer = NULL;
				int fatfs_size = 0;

				void *pwroff_buffer = NULL;
				int pwroff_size = 0;

				void *iomanx_buffer = NULL;
				int iomanx_size = 0;

				void *filexio_buffer = NULL;
				int filexio_size = 0;

				// PRE-BOOT PHASE: While OPL's file emulator is still working perfectly,
				// we MUST copy the drivers off the ISO virtual disk space into EE RAM.

				load_irx_to_ee_buffer("cdrom0:\\BDM.IRX;1", &bdm_buffer, &bdm_size);
				load_irx_to_ee_buffer("cdrom0:\\BDMFSFAT.IRX;1", &fatfs_buffer, &fatfs_size);
				load_irx_to_ee_buffer("cdrom0:\\USBD.IRX;1", &usbd_buffer, &usbd_size);
				load_irx_to_ee_buffer("cdrom0:\\USBMASS.IRX;1", &usb_mass_buffer, &usb_mass_size);

				load_irx_to_ee_buffer("cdrom0:\\IOMANX.IRX;1", &iomanx_buffer, &iomanx_size);
				load_irx_to_ee_buffer("cdrom0:\\FILEXIO.IRX;1", &filexio_buffer, &filexio_size);

				load_irx_to_ee_buffer("cdrom0:\\POWEROFF.IRX;1", &pwroff_buffer, &pwroff_size);

				padPortClose(PAD_PORT, PAD_SLOT);
				padEnd();
				// safely close all mass, dev9 files & devices
				closeResourcesSafely();

				// Reset IOP to standard modules, clearing existing hooks and blockes devices
				DEBUG_LOG2("Resetting & Rebooting IOP...");
				// 1. Terminate any active system file and RPC connections gracefully
				SifExitIopHeap();
				SifLoadFileExit();
				SifExitRpc();
				iopMonitorLoaded = false;

				DEBUG_LOG2("IOP boot with rom0:UDNL rom0:EELOADCNF");
				// 2. HARD RESET: Instruct the kernel to clear the IOP using the raw ROM boot files.
				// This forces OPL's resident hooks to drop out of memory.
				while (!SifIopReset("rom0:UDNL rom0:EELOADCNF", 0)) {
						// Wait until the reset request is accepted.
				}
				while (!SifIopSync()) {
						// Wait for the clean IOP reset to complete.
				}
				// 3. Reinitialize the standard communication pathways
				SifInitRpc(0);
				SifInitIopHeap();
				SifInitRpc(0); // Reinitialize RPC after the IOP restart.
				while (!SifIopSync()) {
				}
				// Dem IOP eine Millisekunde Zeit geben, um den ersten Boot-Interrupt-Rausch zu
				// verarbeiten
				nopdelay();
				nopdelay();

				DEBUG_LOG2("Reinitialising modules....");
				/*

				Why SifStopModule Fails on usbd.irx

				1. Hardware State & Threads: usbd manages the physical USB hardware. If the module
				has spawned active threads or registered interrupt handlers (which it does), calling
				SifStopModule will fail if the module's internal _stop routine determines it cannot
				safely shut down.
				2. Linked Dependencies: If any other IRX module that uses USB capabilities (such as
				usbmass.irx, ps2mouse.irx, or PADman) is already loaded, the IOP kernel will block
				usbd from unloading to prevent a crash.
				3. ROM Version Limits: ROM versions of usbd were often not compiled with
				unbinding/stopping support to save space, meaning their _stop entry point might just
				return an error or MODULE_RESIDENT_END.
				*/
				// check if usbd is loaded from ROM and stop and unload it to replace with
				// provided version from ISO
				// do this early to avoid padman to block unloading
				getIopModuleList(false);
				size_t midx;
				int mres;
				if (strCmpIopModuleList("usbd", &midx)) { // already loaded usbd from ROM?
						DEBUG_LOG2("USBD found...unload to load new version.");
						int action = SifStopModule(midx, 0, NULL, &mres);
						while (!SifIopSync()) {
						}
						if (action >= 0 && mres == 0) {
								DEBUG_LOG2("USBD stop successful.");

						} else {
								DEBUG_LOG2("USBD stop failed (ret=%d, mres=%d).", action, mres);
								// Falls Stoppen fehlschlägt, versuchen einige Loader, die neue
								// Version mit SifLoadStartModule in einen neuen Slot zu zwingen.
						}

						action = SifUnloadModule(midx);
						while (!SifIopSync()) {
						}
						if (action >= 0) {
								DEBUG_LOG2("USBD unload successful.");

						} else {
								DEBUG_LOG2("USBD unload failed (ret=%d, mres=%d).", action, mres);
								printf("USBD unload failed (ret=%d, mres=%d).\n", action, mres);
								// Falls Stoppen fehlschlägt, versuchen einige Loader, die neue
								// Version mit SifLoadStartModule in einen neuen Slot zu zwingen.
						}
				}

				// Reload our module stack

				initController();

				SifLoadFileInit();
				SifLoadModule("rom0:CDVDMAN", 0, NULL);
				SifLoadModule("rom0:CDVDFSV", 0, NULL);
				while (!SifIopSync()) {
				}

				sbv_patch_enable_lmb();

				int load_irx_buffer(const char *modName, void **buffer, int *size)
				{
						int module_result = 0;
						int module_id = 0;
						if (*buffer && *size > 0) {
								module_id =
									SifExecModuleBuffer(*buffer, *size, 0, NULL, &module_result);
								printf("Load %s buffer. Res=%d, ID=%d ", modName, module_result,
									   module_id);
						}
						if (module_id > 0)
								printf("..Success\n");
						else
								printf("..Failed\n");
						while (!SifIopSync()) {
						}
						return module_id;
				}

				int mod_id;

				// Load powerOff handler
				load_irx_buffer("poweroff", &pwroff_buffer, &pwroff_size);

				// Load USBD (Hardware controller)
				load_irx_buffer("usbd", &usbd_buffer, &usbd_size);

				// Load bdm (Block Device Manager)
				load_irx_buffer("bdm", &bdm_buffer, &bdm_size);
				// Load usb mass bd driver
				load_irx_buffer("usb_mass", &usb_mass_buffer, &usb_mass_size);
				// Load FATFS (File System mapping layer)
				load_irx_buffer("bd_fatfs", &fatfs_buffer, &fatfs_size);

				// Load and Init FileXio module

				mod_id = load_irx_buffer("iomanx", &iomanx_buffer, &iomanx_size);

				if (mod_id > 0)
						mod_id = load_irx_buffer("filexio", &filexio_buffer, &filexio_size);

				if (mod_id > 0)
						fileXioInit();

				while (!SifIopSync()) {
				}

				if (usbd_buffer != NULL)
						free(usbd_buffer);
				if (bdm_buffer != NULL)
						free(bdm_buffer);
				if (fatfs_buffer != NULL)
						free(fatfs_buffer);
				if (usb_mass_buffer != NULL)
						free(usb_mass_buffer);
				if (pwroff_buffer != NULL)
						free(pwroff_buffer);
				if (filexio_buffer != NULL)
						free(filexio_buffer);

				DEBUG_LOG("Waiting for USB to initialize...");
				sleep_ms(1000);
				getIopModuleList(true);

				saveLogToMass(timecodeFilename());

				/*
				DEBUG_LOG("Console will shutdown in 15 seconds...");

				for(int frame=0; frame < 50*15; frame++) {
					PS2ReadBenchmarkOrb_Animate(gsGlobal, -1, -1, orbRadiusSaved);
				}
				*/
				waitMessageChoice("Press anything to shutdown", PAD_ALL, PAD_ALL);
		}

		scr_logf("Exiting Program...");

		// shutdown animation

		PS2ReadBenchmarkOrb_Clear(false);

		u32 fadeBackground;
		for (size_t frames = 0; frames < 127; frames += 1) {
				// radius ~ frames
				fadeBackground = RGBA(0, 0, 0, frames);
				gsKit_prim_sprite(gsGlobal, 0, 0, 640, gsGlobal->Height, 1, fadeBackground);

				PS2ReadBenchmarkOrb_Animate(gsGlobal, -1, -1, frames * 25 / 6);
		}

		closeResourcesSafely();

		padPortClose(PAD_PORT, PAD_SLOT);
		padEnd();
		gsKit_vram_clear(gsGlobal);
		gsKit_deinit_global(gsGlobal);

		if (checkModuleLoadedQuiet("poweroff_handler"))
				poweroffShutdown(); // use libpwroff

		return;
}

bool user_interface(int argc, char *argv[])
{
		// Variable Init
		scr_setbgcolor(0);
		scr_setfontcolor(0xffffff);
		scr_setcursorcolor(0xffffff);

		// Logo Animation
		PS2ReadBenchmarkLogo_InitAnimation(gsGlobal, 0, 0);
		// reset animation counter
		ani = 0;
		PS2ReadBenchmarkOrb_Init(gsGlobal);

		// Draw line for optical NTSC Height Limit
		gsKit_prim_line(gsGlobal, 0, 448, 640, 448, 2, COLOR_GREY);

		// Draw lines for separating text boxes

		gsKit_prim_line(gsGlobal, 0, 410, 640, 410, 2, COLOR_GREY);

		gsKit_vsync_wait();
		gsKit_queue_exec(gsGlobal);

		scr_putString(440, 40, VERSION);

		scr_putStringColor(OVERVIEW_X, 436, BUILD_INFO, COLOR_GREY);

		scr_putStringColor(OVERVIEW_X - 3 * 8, 426, creditsText[1], COLOR_GREY);

		if (log_count == 0) {
				scr_logf("* This program comes with ABSOLUTELY");
				scr_logf("* NO WARRANTY. Licensed under the ");
				scr_logf("* Academic Free License version 3.0,");
				scr_logf("* see the LICENSE file for details.");
				scr_logf("* Use it at your own risk. The Authors ");
				scr_logf("* are not responsible for any damage or ");
				scr_logf("* data loss resulting from its use.");
		}

		if (argc > 0 && argv[0] != NULL) {
				DEBUG_LOG2("App reported location (argv[0]):");
				DEBUG_LOG2("       %s", argv[0]);
		} else {
				DEBUG_LOG2("App argv[0]: nicht verfuegbar");
		}

		scr_logf("PS2 ISO Benchmark %s", VERSION);
		scr_logf("%s", BUILD_INFO);

		load_iop_IOPMONI();

		memory_log();

		// ROM Ver Logging
		char rom_name[17];
		GetRomName(rom_name);
		rom_name[14] = 0;
		scr_logf("ROM Name   : %s", rom_name);

		// Read Clock from scecd (mechacon)
		sceCdReadClock(&myclock);
		configConvertToLocalTime(&myclock);

		scr_logf("System Time: %04d-%02d-%02d %02d:%02d:%02d", btoi(myclock.year) + 2000,
				 btoi(myclock.month), btoi(myclock.day), btoi(myclock.hour), btoi(myclock.minute),
				 btoi(myclock.second));

		// Try reading Model Name
		sceCdInit(SCECdINoD);
		ReadModelName(rom_name, modelName);
		
		
		//create short name e.g. SCPH-30K
		if(modelName[0] != 'U') {
			modelName[7] = 'K';modelName[8] = '\0';
		}
				
		 
		scr_logf("PS2 Model  : %s", modelName);
		char consoleInfo[48];
		ReadConsoleInfo(rom_name, consoleInfo, sizeof consoleInfo);
		scr_logf("%s", consoleInfo);

		// -----------------------------------

		/*
		if(!checkModuleLoadedQuiet("ttyrpc"))
			 load_iop_TTYRPC();
		*/

		benchResult_t result[20] = {0};
		num_result = 0;

		scr_logf("-- Program initialized and ready. --");

		// Print Main Menu
		char text[32];

		u32 button;
		int choice = num_result - 1;

		

		

		while (1) {

				gsKit_vsync_wait();
				gsKit_queue_exec(gsGlobal);

				resetButtons();

				drawButtonAndLabel(BTN_START, "Start Benchmark");

				drawButtonAndLabel(BTN_TRIANGLE, "Options");

				drawButtonAndLabel(BTN_SQUARE, "Save Log to USB");

				if (plotIsDisplayed) {
						drawButtonAndLabel(BTN_CIRCLE, "Toggle Graph");
				} else {
						drawButtonAndLabel(-1, ""); // empty slot, space is reserved
				}

				drawButtonAndLabel(BTN_DPAD, "Move Log");

				drawButtonAndLabel(BTN_R2, "Credits");

				drawButtonAndLabel(BTN_SELECT, "Exit / Reset");

				button = waitMessageChoice("Main Menu", PAD_ALL, PAD_ALL);

				if (button == PAD_CIRCLE) {
						choice++;
						if (choice >= num_result)
								choice = 0;

						if (num_result > 0)
								plotResult(gsGlobal, &result[choice]);
				}

				if (button == PAD_SQUARE) {
						if (saveLogAtShutdown) {
								scr_logf("Detected running USB environment.");
								scr_logf("-> Scheduled log writing on exit.");
								continue;
						}

						load_usb_driver();

						saveLogToMass(timecodeFilename());
				}

				if (button == PAD_SELECT) {
						clearMenu();

						resetButtons();
	
						drawButtonAndLabel(BTN_L1, "Reset Program");
						drawButtonAndLabel(BTN_R1, "Exit & Shutdown");
						drawButtonAndLabel(BTN_TRIANGLE, "Back");

						button = waitMessageChoice("* Warning: Unsaved data will be lost! *",
												   PAD_ALL, PAD_ALL);

						clearMenu();

						if (button == PAD_R1) {
								return false;
						}

						if (button == PAD_L1) {
								return true;
						}

						button = 0;
				}

				if (button == PAD_R2) {
						clearMenu();
						// Draw Credits overlay
						u32 fadeBackground;
						for (size_t frames = 0; frames < 20; frames += 1) {
								fadeBackground = RGBA(0, 0, 0, frames);
								gsKit_prim_sprite(gsGlobal, LOG_X_POS, LOG_Y_POS,
												  LOG_X_POS + 8 * LOG_COLS_VISIBLE,
												  LOG_Y_POS + LOG_LINES_VISIBLE * 9, 1,
												  fadeBackground);
								gsKit_vsync_wait();
								gsKit_queue_exec(gsGlobal);
						}

						scr_putStringColor(LOG_X_POS + 2 + 20, LOG_Y_POS + 20,
										   "CREDTIS:", COLOR_LIGHT);
						for (int i = 0; i < creditsLines; i++) {
								scr_putStringColor(LOG_X_POS + 2 + 20, LOG_Y_POS + 30 + i * 9,
												   creditsText[i], COLOR_MAIN);
						}

						resetButtons();

						drawButtonAndLabel(BTN_R2, "Back to Menu");

						button = waitMessageChoice("* Credits *", PAD_R2, PAD_R2);

						log_redraw();

						button = 0;
				}

				if (button == PAD_START) {

						clearMenu();

						// clear results
						for (int i = 0; i < num_result; i++) {
								result[i] = (benchResult_t){0};
						}

						// Close Orb animation
						if (num_result == 0) {
								for (int i = orbRadiusSaved; i > 0; i -= 2) {
										PS2ReadBenchmarkOrb_Animate(gsGlobal, 500, 200, i);
								}
								u32 fadeBackground;
								for (size_t frames = 0; frames < 0x10; frames += 1) {
										// radius ~ frames
										fadeBackground = RGBA(0, 0, 0, 0x20);
										gsKit_prim_sprite(gsGlobal, PLOT_X, PLOT_Y, PLOT_X + PLOT_W,
														  OVERVIEW_Y + OVERVIEW_H, 1,
														  fadeBackground);
										gsKit_vsync_wait();
										gsKit_queue_exec(gsGlobal);
								}
						}

						runBenchmark(result);
						// Free Buffers to prevent memory leak when benchmark fails

						memory_log();
						scr_clearString(10, 39 * 9, text);
				}

				if (button == PAD_DOWN && log_cursor < (log_count - LOG_LINES_VISIBLE)) {
						log_cursor++;
						log_redraw();
				}

				if (button == PAD_UP && log_cursor > 0) {
						log_cursor--;
						log_redraw();
				}

				// Options Menu

				if (button == PAD_TRIANGLE) {
						clearMenu();
						while (1) {

								resetButtons();

								snprintf(text, sizeof(text), "Data File:   %-14s",
										 dataLabel[datafile]);
								drawButtonAndLabel(BTN_DPAD, text);

								snprintf(text, sizeof(text), "Access Mode: %-12s ",
										 modeLabel[rmode]);
								drawButtonAndLabel(BTN_CIRCLE, text);

								drawButtonAndLabel(BTN_SQUARE, "List IOP Modules");
								drawButtonAndLabel(BTN_TRIANGLE, "Back");

								drawButtonAndLabel(-1, ""); // skip 2 entries
								drawButtonAndLabel(-1, "");

								snprintf(text, sizeof(text), "Debug [L%1d]", debugLevel);
								drawButtonAndLabel(BTN_R1, text);

								if (debugLevel > 1)
										drawButtonAndLabel(BTN_CROSS, "Check for mass:/");

								button = waitMessageChoice("Options", PAD_ALL, PAD_ALL);

								if (datafile < NUM_DATA - 1 && button == PAD_RIGHT) {
										datafile++;
								}

								if (datafile > 0 && button == PAD_LEFT) {
										datafile--;
								}

								if (button == PAD_CIRCLE) {
										if (rmode == MODE_FILEIO)
												rmode = MODE_CDVD_STREAMING;
										else if (rmode == MODE_CDVD_STREAMING)
												rmode = MODE_CDVD_NONSTR;
										else
												rmode = MODE_FILEIO;
								}

								if (button == PAD_CROSS) {
										if (debugLevel <= 1)
												continue;

										scr_logf("Checking available mass devices...");
										massAvailable(true);
								}

								if (button == PAD_SQUARE) {
										// Check if certain module is loaded
										getIopModuleList(true);
								}

								if (button == PAD_R1) {
										debugLevel++;
										if (debugLevel > 2)
												debugLevel = 0;
								}

								if (button == PAD_TRIANGLE) {
										clearMenu();
										break;
								}

								if (button == PAD_DOWN &&
									log_cursor < (log_count - LOG_LINES_VISIBLE)) {
										log_cursor++;
										log_redraw();
								}

								if (button == PAD_UP && log_cursor > 0) {
										log_cursor--;
										log_redraw();
								}
						}
						button = 0;
				}
		}

		return true;
}



int main(int argc, char *argv[])
{

		//SifExitIopHeap();
		//SifLoadFileExit();
		//SifExitRpc();

		// PS2 IOP Init
		SifInitRpc(0);

		while (!SifIopReset("", 0)) {
		} // Wait until the reset request is accepted.

		while (!SifIopSync()) {
		} // Wait for the IOP reset to finish.

		SifInitRpc(0); // Reinitialize RPC after the IOP restart.
		SifLoadFileInit();

		// get  iop module list at iso launch, do not print
		getIopModuleList(false);
		guessLaunchMethod(guessStorage, sizeof guessStorage);

		// check active usb environment (e.g. opl launched iso from usb mass)
		if (checkModuleLoadedQuiet("usbmass")) {
				saveLogAtShutdown = true;
		}
		
		int module_id;

		initController();
		// SifLoadModule("rom0:LIBSD", 0, NULL);
		
		
		SifLoadModuleFromDevice("cdvdman","rom0", "CDVDMAN");
		SifLoadModuleFromDevice("cdvdfs","rom0", "CDVDFSV");
		
		sleep_ms(200);
		
		// check if cdrom0: is available
		if(deviceAvailable("cdrom0")) {
			strcpy(discDevice,"cdrom0");
		}
		
		// support loading from disc via uLaunchelf
		if(deviceAvailable("cdfs")) {
			strcpy(discDevice,"cdfs");
		}
		
		
		SifLoadModuleFromDevice("iomanx",discDevice, "\\IOMANX.IRX;1");
		
		module_id = SifLoadModuleFromDevice("iox",discDevice, "\\FILEXIO.IRX;1");
		if (module_id > 0) {
				fileXioInit();
		} 

		// Setup LIBPOWEROFF
		module_id = SifLoadModuleFromDevice("poweroff",discDevice, "\\POWEROFF.IRX;1");
		if (module_id > 0) {
				poweroffInit();
				poweroffSetCallback((void *)shutdownSequence, NULL);
		}



		// PS2 Initialize App Screen Video Out
		init_gs();
		// Reset Screen
		gsKit_clear(gsGlobal, 0x000000);

		// generate textures
		printf("Generating textures...\n");
		generate_textures(gsGlobal);

		bool resetUI = true;

		while (resetUI) {

				// Reset Log
				log_count = 0;
				for (int i = 0; i < LOG_LINES; i++)
						log_lines[i][0] = '\0';

				// reset plot
				plotIsDisplayed = false;
				orbRadiusOffsetActive = false;

				resetUI = user_interface(argc, argv);
		}

		shutdownSequence();
		return 0;
		SleepThread();
}
