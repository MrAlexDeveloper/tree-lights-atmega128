#
# Project: ATmega128 51-LED Xmas Tree Lights
# Author: Lekhtin / UncleAlexDev / AK
# Copyright (c) 2026
# Dual Licensed:
# 1) Non-commercial use: Free under CC BY-NC-SA 4.0 (Attribution required).
# 2) Commercial use: Strictly prohibited without prior notice and a Commercial License.
# Contact: avl.mail.post@gmail.com
#

RAYLIB_PATH = ../raylib/raylib-lnx

CC = gcc

CFLAGS = -O2 -Wall -I$(RAYLIB_PATH)/include
LDFLAGS = -L$(RAYLIB_PATH)/lib -lraylib -lGL -lm -lpthread -ldl -lrt -lX11

all: tree_sim

tree_sim: tree_sim.c
	$(CC) tree_sim.c -o tree_sim $(CFLAGS) $(LDFLAGS)

clean:
	rm -vf tree_sim.exe
