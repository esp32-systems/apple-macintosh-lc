//
//      How a file is started from the command line : see shared/systems/common/runtime/arguments.c.
//
#define START_RULES ".hda .hfv .dsk .vhd : -disk0 %s" , \
                    "* : -floppy %s"
