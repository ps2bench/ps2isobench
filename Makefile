#
# PS2 ISO Benchmark — PS2 application to benchmark ISO and disc drive read speeds
# Copyright (c) 2026 HakuPS2
#
#
# SPDX-License-Identifier: AFL-3.0
# Licensed under the Academic Free License version 3.0
# Review LICENSE file for further details.
#
#
# Built with PS2SDK v2.0.0 from ps2dev/ps2dev
#       Licenced under Academic Free License version 2.0
# Built with gsKit from ps2dev/gsKit
#      Licenced under Academic Free License version 2.0

.DEFAULT_GOAL := all

EE_BIN  = PS2ISOBENCH.ELF

KERNEL_NOPATCH = 1

EE_SRC_DIR = src/

EE_OBJS_DIR = obj/

EE_OBJS = main.o prog_logo.o  modelname.o ui_graphic.o common.o ee_rpc.o
EE_OBJS := $(EE_OBJS:%=$(EE_OBJS_DIR)%)


EE_INCS := -I. -Iinclude -I$(PS2SDK)/ports/include -I$(PS2SDK)/ee/include -I$(PS2SDK)/common/include -I$(PS2DEV)/gsKit/include 
EE_LDFLAGS := -L./lib -L$(PS2SDK)/ports/lib -s

EE_LIBS = -L$(PS2DEV)/gsKit/lib  -L$(PS2SDK)/ports/lib -lpad  -lgskit   -lgskit_toolkit   -ldmakit  -lfileXio -ldebug   -lpatches  -lxcdvd -lc -lmc -lm -lz -lkernel -lpoweroff  

 

.PHONY: FORCE all

FORCE:
$(EE_SRC_DIR)/version.h: FORCE
	@printf '#define BUILD_INFO "Built: %s; Commit: %s"\n' \
	"$$(date -u +%Y-%m-%d)" \
	"$$(git rev-parse --short HEAD 2>/dev/null || echo unknown)" > $@
	@printf "Generated updated version.h..\n"



$(EE_OBJS_DIR)%.o: $(EE_SRC_DIR)%.c | $(EE_OBJS_DIR)
	@echo -e "\033[1m CC  - $@\033[0m"
	$(EE_CC) $(EE_CFLAGS) $(EE_INCS) -c $< -o $@
 

onlyelf: FORCE $(EE_SRC_DIR)/version.h $(EE_BIN)
	$(MAKE) -C iopmoni_irx/  all 


all: onlyelf
	@bash build_iso.sh	
 
clean:
	rm -f $(EE_OBJS) $(EE_BIN)

install:

include $(PS2SDK)/samples/Makefile.pref
include $(PS2SDK)/samples/Makefile.eeglobal
