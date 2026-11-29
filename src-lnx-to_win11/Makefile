#
# Project: ATmega128 51-LED Xmas Tree Lights
# Author: Lekhtin / UncleAlexDev / AK
# Copyright (c) 2026
# 1) Non-commercial use: Free under CC BY-NC-SA 4.0 (Attribution required).
# 2) Commercial use: Strictly prohibited without prior notice and a Commercial License.
# Contact: avl.mail.post@gmail.com
#

RAYLIB_PATH = ../raylib/raylib-win64

CC = x86_64-w64-mingw32-gcc

CFLAGS = -O2 -Wall -I$(RAYLIB_PATH)/include
LDFLAGS = -L$(RAYLIB_PATH)/lib -lraylib -lopengl32 -lgdi32 -lwinmm -mwindows -static

all: tree_sim.exe

tree_sim.exe: tree_sim.c
	$(CC) tree_sim.c -o tree_sim.exe $(CFLAGS) $(LDFLAGS)

clean:
	rm -vf tree_sim.exe
