# OpenMP dynamic-affinity scheduler

CC     = cc
CFLAGS = -O3 -fopenmp
LIBS   = -lm

TARGETS = loops2 loops2_simple loops2_advanced

.PHONY: all clean

all: $(TARGETS)

loops2: loops2.c
	$(CC) $(CFLAGS) $< -o $@ $(LIBS)

loops2_simple: loops2_simple.c
	$(CC) $(CFLAGS) $< -o $@ $(LIBS)

loops2_advanced: loops2_advanced.c
	$(CC) $(CFLAGS) $< -o $@ $(LIBS)

clean:
	rm -f $(TARGETS)