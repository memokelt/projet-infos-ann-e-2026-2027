# Makefile — Crash Tech
#   make        : compile le programme ./crashTech
#   make clean  : supprime les fichiers générés par la compilation

CC      = gcc
CFLAGS  = -Wall -Wextra -std=c99 -O2 -Iinclude
EXEC    = crashTech

SRC_DIR = src
OBJ_DIR = obj

