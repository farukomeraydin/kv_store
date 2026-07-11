CC?=cc
CFLAGS=-std=c11 -O2 -Wall -Wextra -Wpedantic -Werror
all: kv
kv: kv.c
	$(CC) $(CFLAGS) -o $@ $<
clean:
	rm -f kv *.db
