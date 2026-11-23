CC ?= cc
PKG_CONFIG ?= pkg-config
PACKAGES = gtk+-3.0 json-glib-1.0 gmodule-2.0
CPPFLAGS += $(shell $(PKG_CONFIG) --cflags $(PACKAGES))
CFLAGS ?= -O2
CFLAGS += -std=c11 -Wall -Wextra -Werror
LDLIBS += $(shell $(PKG_CONFIG) --libs $(PACKAGES)) -lm

.PHONY: all check test
all: matrix.so

matrix.so: matrix.c vendor/window.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -fPIC -shared -Wl,-z,defs $(LDFLAGS) -o $@ matrix.c $(LDLIBS)

preview: preview.c vendor/window.h matrix.so
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ preview.c $(LDLIBS)

matrix-test: matrix-test.c matrix.c vendor/window.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ matrix-test.c $(LDLIBS)

test: matrix-test
	./matrix-test

# Run under an isolated display for automated checks; this never locks a session.
check: matrix.so preview test
	./preview --check
