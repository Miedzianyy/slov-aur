CC ?= gcc
CFLAGS ?= -O2 -Wall -Wextra
PREFIX ?= /usr

all: slovc

slovc: slovc.c
	$(CC) $(CFLAGS) slovc.c -o slovc

install: slovc
	install -Dm755 slovc "$(DESTDIR)$(PREFIX)/bin/slovc"

clean:
	rm -f slovc .slov_out.c .slov_out.cpp

.PHONY: all install clean
