# Makefile — Crash Tech
#   make        : compile le programme ./crashTech
#   make clean  : supprime les fichiers générés par la compilation

CC      = gcc
CFLAGS  = -Wall -Wextra -std=c99 -O2 -Iinclude
EXEC    = crashTech

SRC_DIR = src
OBJ_DIR = obj

SRC = $(wildcard $(SRC_DIR)/*.c)
OBJ = $(SRC:$(SRC_DIR)/%.c=$(OBJ_DIR)/%.o)

all: $(EXEC)

$(EXEC): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^

# Chaque .o dépend de son .c et de tous les en-têtes (simple et sûr)
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c $(wildcard include/*.h) | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

clean:
	rm -rf $(OBJ_DIR) $(EXEC)

.PHONY: all clean
