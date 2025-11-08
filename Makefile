CC = gcc
CFLAGS = -static -Wall

# All programs to build
PROGS = test exp1_sleep exp2_selfstate exp3_signals

# Default target
all: $(PROGS)

# Original test program
test: test.c
	$(CC) $(CFLAGS) -o $@ $<

# Test programs
exp1_sleep: exp1_sleep.c
	$(CC) $(CFLAGS) -o $@ $<

exp2_selfstate: exp2_selfstate.c
	$(CC) $(CFLAGS) -o $@ $<

exp3_signals: exp3_signals.c
	$(CC) $(CFLAGS) -o $@ $<

# Clean target
clean:
	rm -f $(PROGS) *.o

.PHONY: all clean

