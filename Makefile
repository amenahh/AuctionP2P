CC = gcc
CFLAGS = -Wall -Wextra -g -I./src/headers -I./src/headers/structs

SRCDIR = src
LAUNCHDIR = $(SRCDIR)/launch
MESSDIR = $(SRCDIR)/messages
CONSENSUSDIR = $(SRCDIR)/consensus
BUILDDIR = build

SOURCES = \
    $(LAUNCHDIR)/network.c \
    $(LAUNCHDIR)/peers.c \
    $(LAUNCHDIR)/join_enchere.c \
    $(MESSDIR)/struct_mess.c \
    $(MESSDIR)/messages.c \
    $(SRCDIR)/main.c \
    $(CONSENSUSDIR)/consensus.c \

OBJECTS = $(patsubst $(SRCDIR)/%.c,$(BUILDDIR)/%.o,$(SOURCES))

TARGET = auctionP2P

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) -o $@ $(OBJECTS)

$(BUILDDIR)/%.o: $(SRCDIR)/%.c
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf $(BUILDDIR) $(TARGET)

rebuild: clean all

.PHONY: all clean rebuild
