CC      = gcc
CFLAGS  = -Wall -Wextra -std=c99 -O2
TARGET  = tarsau
OBJS    = tarsau.o archive.o extract.o utils.o

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

tarsau.o:  tarsau.c  archive.h extract.h utils.h
archive.o: archive.c archive.h utils.h
extract.o: extract.c extract.h utils.h
utils.o:   utils.c   utils.h

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean
