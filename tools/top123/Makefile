# Host build of top (Sozobon 2.0 source + v123 reconstruction changes).
CC = cc
CFLAGS = -std=gnu89 -w -Wno-error=return-mismatch -Wno-error=implicit-int \
         -Wno-error=implicit-function-declaration -O -DUNIX=1
SRC = main.c io.c util.c sym.c func.c branch.c inst.c opcodes.c \
      health.c data.c peep1.c peep2.c peep3.c reg.c

top123: $(SRC)
	$(CC) $(CFLAGS) -o top123 $(SRC)

clean:
	rm -f top123
