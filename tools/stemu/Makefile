CC      ?= cc
CFLAGS  ?= -O2 -std=c11 -Wall -Wextra -Wno-unused-parameter
OBJS     = main.o m68k.o prg.o os.o fs.o heap.o

stemu: $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

$(OBJS): stemu.h m68k.h

clean:
	rm -f stemu $(OBJS)

.PHONY: clean
