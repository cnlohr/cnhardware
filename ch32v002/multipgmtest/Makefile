all : multipgmtest

CFLAGS:=-g -I../../ch32v003fun/minichlink
LDFLAGS:=-lpthread ../../ch32v003fun/minichlink/minichlink.so

multipgmtest : multipgmtest.c
	gcc -o $@ $^ $(CFLAGS) $(LDFLAGS)

clean :
	rm -rf *.o *~ multipgmtest

