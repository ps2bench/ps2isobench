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

#include "ee_rpc.h"
#include "common.h"
#include <kernel.h>
#include "ui_graphic.h"
#include <loadfile.h>

#define MAX_LOADED_IRX 16
const char *my_loaded_irx[MAX_LOADED_IRX];
static int count_loaded_irx = 0;

/* IOP Module Loader from path */
int load_irx(const char *path)
{

		if (path == NULL || strlen(path) >= 32)
				return -1;

		DEBUG_LOG2("Try to load %s", path);

		// see, if we already loaded that module before
		for (int i = 0; i < count_loaded_irx; ++i) {
				if (sizeof(my_loaded_irx[i]) > 0 && strcmp(my_loaded_irx[i], path) == 0) {
						DEBUG_LOG("Module already loaded, %s", path);
						return 0;
				}
		}

		// int module_id = SifLoadModule(path, 0, NULL);
		int mod_res = 0;
		int module_id = SifLoadStartModule(path, 0, NULL, &mod_res);

		if (module_id < 0) {
				scr_logf("[x] Failed load %s: %d", path, module_id);
				DEBUG_LOG("module_id=%d, _start_res=%d", module_id, mod_res);
				return -1;
		}

		while (!SifIopSync()) {
		}

		if (count_loaded_irx < MAX_LOADED_IRX)
				my_loaded_irx[count_loaded_irx++] = path;

		DEBUG_LOG2("Loaded %s", path);
		DEBUG_LOG2("   id=%d, _start_res=%d", module_id, mod_res);

		return 0;
}

static SifRpcClientData_t client __attribute__((aligned(64)));
static iop_metrics_t ee_rpc_buffer __attribute__((aligned(64)));

iop_metrics_t cached_metrics = {0, 0, 0, 0};
static int rpc_is_pending = 0;
void update_iop_metrics(int mode)
{

		if (rpc_is_pending) {
				if (SifCheckStatRpc(&client) == 0) {
						// Daten sicher kopieren, da DMA-Transfer abgeschlossen
						cached_metrics = ee_rpc_buffer;
						rpc_is_pending = 0;
				}
		}

		// 2. Wenn frei, neuen Kombi-Request starten
		if (!rpc_is_pending) {
				// mode == 0 => WAIT FOR ANSWER; BLOCKS EE
				if (mode != 0)
						mode = SIF_RPC_M_NOWAIT;

				int ret = SifCallRpc(&client, 1, mode, NULL, 0, &ee_rpc_buffer,
									 sizeof(ee_rpc_buffer), NULL, NULL);

				if (ret >= 0) {
						rpc_is_pending = 1;
				} else {
						DEBUG_LOG("Rpc fn=%d could not be queued, ret=%d", 1, ret);
				}
		}
}
bool iopMonitorLoaded = false;
int load_iop_IOPMONI()
{

		if (iopMonitorLoaded)
				return 0;

		load_irx("cdrom0:\\IOPMONI.IRX;1");

		SifInitRpc(0);

		memset(&client, 0, sizeof(client));

		DEBUG_LOG2("Attempting bind to IOP RPC Server ID=%d", (unsigned)RPC_ID_IOPMONI);
		int ret = 0;
		while (client.server == 0) {
				SifBindRpc(&client, RPC_ID_IOPMONI, 0);
				nopdelay();
				if (ret++ > 100) {
						break;
				}
		}

		if (client.server == 0) {
				DEBUG_LOG("Failed to bind rpc server.");
				return -1;
		}

		DEBUG_LOG2("Server address: %p", (void *)client.server);

		DEBUG_LOG2("RPC result address: %p", &ee_rpc_buffer);

		// preload data for display
		update_iop_metrics(0);

		// dont load twice
		iopMonitorLoaded = true;

		return 0;
}
