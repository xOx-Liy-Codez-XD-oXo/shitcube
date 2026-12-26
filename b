gcc main.c \
\
gekko/dol.c \
gekko/elf.c \
gekko/hardware_reg.c \
gekko/instruction.c \
gekko/interpreter.c \
gekko/memory.c \
gekko/opcode.c \
global/endian.c \
graphics/xfb.c \
\
-o shitcube \
\
-Wall -Wpedantic \
-std=c99 \
-O3 -ffast-math \
-march=native \
\
-DLE -DSHITCUBE_SDL -lsdl2 
