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


#include "irx_imports.h"

#include "iop_metrics.h"

#define MODNAME "IOPMONIT"
#define VERSION_MAJOR 1
#define VERSION_MINOR 2

IRX_ID(MODNAME, VERSION_MAJOR, VERSION_MINOR);

#define MPRINTF(str, ...) printf(MODNAME ":" str, ##__VA_ARGS__)

static unsigned int iop_cpu_usage = 0;
static unsigned int total_idle_ticks = 0;

static SifRpcDataQueue_t rpc_queue __attribute__((aligned(64)));
static SifRpcServerData_t rpc_server __attribute__((aligned(64)));

// Puffer muss 64-Byte-aligned sein für SIF DMA
static iop_metrics_t rpc_metrics_buffer __attribute__((aligned(64)));

void *rpc_handler(int fno, void *data, int size)
{

		if (fno == 1) {
				rpc_metrics_buffer.proc_usage = iop_cpu_usage;
				rpc_metrics_buffer.free_ram = QueryTotalFreeMemSize();
		}
		return &rpc_metrics_buffer;
}

static void rpc_loop_thread(void *arg)
{
		(void)arg;
		// printf("IOP: RPC loop thread entered\n");
		SifRpcLoop(&rpc_queue);
}

#define REFRESH_INTERVAL_MS 500

// Der Idle-Monitoring Thread auf dem IOP
void iop_idle_thread(void *arg)
{
		int tmid = AllocHardTimer(1 /*sysclock*/, 32 /*size*/, 1 /*prescale*/);
		// int AllocHardTimer(int source, int size, int prescale);
		MPRINTF("Allocated TimerID: %d\n", tmid);

		// Berechnungsgrenze für 500ms auf dem IOP (36864000 Zyklen/Sekunde)
		unsigned int target_ticks = (36864000 / 1000) * REFRESH_INTERVAL_MS;

		unsigned int last_tick = GetTimerCounter(tmid);
		unsigned int interval_start = last_tick;
		unsigned int baseline_ticks = target_ticks; // initialize
		bool first_intervall = true;

		// printf("Target Ticks: %d\n", target_ticks);
		while (1) {
				unsigned int current_tick = GetTimerCounter(tmid);
				DelayThread(10); // Let real idle process take some proc time
				// printf("GetTimerCounter: %d\n", current_tick);

				// Overflow-sichere Differenzberechnung
				total_idle_ticks += baseline_ticks;
				last_tick = current_tick;

				unsigned int sys_ticks_delta = current_tick - interval_start;
				// printf("sys_ticks_delta: %d\n", sys_ticks_delta);
				if (sys_ticks_delta >= target_ticks) {
						if (sys_ticks_delta > 0) {
								// printf("total_idle_ticks: %d\n", total_idle_ticks);
								int idle_percent = (total_idle_ticks * 100) / sys_ticks_delta;
								// printf("idle_percent: %d\n", idle_percent);
								if (idle_percent > 100)
										idle_percent = 100;

								iop_cpu_usage = 100 - idle_percent;

								if (iop_cpu_usage < 0)
										iop_cpu_usage = 0;
								if (iop_cpu_usage > 100)
										iop_cpu_usage = 100;
								// printf("IOP PROC LOAD: %d\n\n", iop_cpu_usage);
						}

						total_idle_ticks = 0;
						interval_start = current_tick;
				}

				// Kooperatives Multitasking auf dem IOP erzwingen
				RotateThreadReadyQueue(126);

				// get baseline ticks for busy idle
				if (first_intervall) {
						baseline_ticks = GetTimerCounter(tmid) - current_tick;
						first_intervall = false;
				}
		}
}

int _start(int argc, char *argv[])
{
		MPRINTF(" v%d.%d starting...\n", VERSION_MAJOR, VERSION_MINOR);

		(void)argc;
		(void)argv;

		sceSifInitRpc(0);

		// Start custom idle thread for idle monitoring

		iop_thread_t idleThread;
		int idleTID;

		idleThread.attr = TH_C;
		idleThread.option = 0;
		idleThread.thread = iop_idle_thread;
		idleThread.stacksize = 2048;
		idleThread.priority = 126; // Wichtig: Niedrigste Priorität vor System-Idle

		idleTID = CreateThread(&idleThread);
		if (idleTID > 0) {
				StartThread(idleTID, NULL);
		} else {
				MPRINTF("Error  creating idle thread.\n");
				return MODULE_NO_RESIDENT_END;
		}

		iop_thread_t thread;
		int tid;

		// Start the loop separately; don't block IRX startup in SifRpcLoop.
		thread.attr = TH_C;
		thread.thread = rpc_loop_thread;
		thread.priority = 100;
		thread.stacksize = 4096;
		thread.option = 0;

		tid = CreateThread(&thread);
		if (tid >= 0)
				StartThread(tid, NULL);
		else {
				MPRINTF("Error  creating rpc thread.\n");
				return MODULE_NO_RESIDENT_END;
		}

		sceSifSetRpcQueue(&rpc_queue, tid);

		sceSifRegisterRpc(&rpc_server, RPC_ID_IOPMONI, rpc_handler, &rpc_metrics_buffer, NULL, NULL,
						  &rpc_queue);

		if (rpc_server.sid) {
				MPRINTF(" Registration IOPMONITOR RPC ID=%08x\n", RPC_ID_IOPMONI);
		}

		return MODULE_RESIDENT_END;
}
