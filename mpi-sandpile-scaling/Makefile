# MPI sandpile scaling
# 2D-decomposed MPI sandpile (C)

MF   = Makefile

CC   = cc
CFLAGS = -O3 -Wall

LFLAGS = $(CFLAGS)

EXE  = sandpile

INC  = \
    sandpile.h \
    arraymalloc.h \
    cart_init.h \
    types.h \
    halo.h

SRC  = \
    sandpile2d.c \
    cart_init.c \
    types.c \
    halo.c \
    arraymalloc.c \
    sandio.c

.SUFFIXES:
.SUFFIXES: .c .o

OBJ  = $(SRC:.c=.o)

.c.o:
	$(CC) $(CFLAGS) -c $<

all: $(EXE)

$(OBJ): $(INC)

$(EXE): $(OBJ)
	$(CC) $(LFLAGS) -o $@ $(OBJ)

$(OBJ): $(MF)

clean:
	rm -f $(EXE) $(OBJ) core
