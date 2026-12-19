#PS2 ISO Benchmark

Open source benchmark, targeted primarily at end users and also developers to provide comparable data of your actual read speeds and seek times when your PS2 console is loading files from ISO container (or actual disc).
Share your results via saved benchmark logfiles.


* Features: *
 - Allows to aquire real-world data for comparing different storage / loader / compression combinations. 
 - Modes: direct file access (fileio layer), disc direct sector access via sceCdRead (cdvd module), streaming disc data via sceStRead (cdvd module)
 - Provides different testdata (random, zero, fmv, sound, textures)
 - Save the logfile to USB (FAT32, exFAT)
 - IOP RAM and PROC load during benchmark
 - List IOP modules currently loaded when running the benchmark

# Screenshot

![Local Image](./doc/screenshot_0.2.5.png "PS2 ISO Bench Screenshot") 

 

# Usage: 

ISO file can be built from source or simply obtained with the provided pre-built ISO (releases).
Apply ISO compression with third party tools e.g. ziso.py, if you want.
Load the ISO in any way / from any storage you want or burn actual disc and boot from disc (yet untested) (this requires your console to support booting homebrew discs).

Follow on screen instructions to perform benchmark.
Log with results can be saved to a FAT32/EXFAT USB drive that is attached to the console.



*! Warning: !*

Benchmarking your actual disc drive may cause wear or damage it. Do this at your own risk.

 
# Built from source: 
Application is built with PS2SDK v.2.0. Setup the PS2DEV environment first. 
A makefile is provided, that will compile the ee and iop code, as well as build the ISO image (will appear in the artifacts folder).





# License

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


# Credits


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