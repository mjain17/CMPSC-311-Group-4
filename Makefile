CC ?= cc
PKG_CONFIG ?= pkg-config
PROJECT_CFLAGS := -std=c11 -Wall -Wextra -pthread
PROJECT_CPPFLAGS := -D_POSIX_C_SOURCE=200809L
SERVER_SOURCES ?= server.c
CLIENT_SOURCES ?= client.c
HEADERS := $(wildcard *.h) protocol.h

.PHONY: all test clean
all: server client

server: $(SERVER_SOURCES) protocol.c $(HEADERS)
	$(CC) $(CPPFLAGS) $(PROJECT_CPPFLAGS) $(CFLAGS) $(PROJECT_CFLAGS) $(LDFLAGS) -o $@ $(SERVER_SOURCES) protocol.c $(LDLIBS)

client: $(CLIENT_SOURCES) protocol.c $(HEADERS)
	@$(PKG_CONFIG) --exists gtk4 || { echo "Install pkg-config and the GTK 4 development files to build the client."; exit 1; }
	$(CC) $(CPPFLAGS) $(PROJECT_CPPFLAGS) $(CFLAGS) $(PROJECT_CFLAGS) $(shell $(PKG_CONFIG) --cflags gtk4) $(LDFLAGS) -o $@ $(CLIENT_SOURCES) protocol.c $(shell $(PKG_CONFIG) --libs gtk4) $(LDLIBS)

test_protocol: test_protocol.c protocol.c protocol.h
	$(CC) $(CPPFLAGS) $(PROJECT_CPPFLAGS) $(CFLAGS) $(PROJECT_CFLAGS) $(LDFLAGS) -o $@ test_protocol.c protocol.c $(LDLIBS)

test: test_protocol
	./test_protocol

clean:
	$(RM) server client test_protocol
