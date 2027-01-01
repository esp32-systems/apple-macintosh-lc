# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      Makefile
#       Purpose :   Tests the floppy drive and its controller, on the PC
#       Date :      28th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************

BUILD = build
PARTS = ../../disk ../../maclc ../../cpu68020 ../../../shared/systems/common ../../../shared/systems/storage ../../../shared/parts/6522
SOURCES = floppy.c ../src/floppy.c ../../maclc/src/swim.c

test: $(BUILD)/floppy
	$(BUILD)/floppy

$(BUILD)/floppy: $(SOURCES) $(foreach p,$(PARTS),$(wildcard $(p)/include/*.h))
	mkdir -p $(BUILD)
	$(CC) -O1 -g -fsanitize=address,undefined -Wall -DRUNTIME $(foreach p,$(PARTS),-I$(p)/include) -o $@ $(SOURCES)

.PHONY: test
