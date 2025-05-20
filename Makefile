CC = gcc
CFLAGS = -Wall -Wextra -g -I./src/headers -I./src/headers/structs

SRCDIR = src
LAUNCHDIR = $(SRCDIR)/launch
<<<<<<< HEAD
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
=======
SALEDIR = $(SRCDIR)/sale
BUILDDIR = build

SOURCES = \
	$(LAUNCHDIR)/network.c \
	$(LAUNCHDIR)/peers.c \
	$(LAUNCHDIR)/join_enchere.c \
	$(SALEDIR)/sale_process.c \
	$(SALEDIR)/sales.c \
	$(SRCDIR)/struct_mess.c \
	$(SRCDIR)/messages.c \
	$(SRCDIR)/udp_message_recv.c \
	$(SRCDIR)/main.c \
	$(SRCDIR)/utils.c

OBJECTS = $(patsubst %.c,$(BUILDDIR)/%.o,$(notdir $(SOURCES)))
>>>>>>> deroulement-vente

TARGET = auctionP2P

all: $(TARGET)

$(TARGET): $(OBJECTS)
<<<<<<< HEAD
	$(CC) $(CFLAGS) -o $@ $(OBJECTS)
=======
	$(CC) $(CFLAGS) -o $@ $(addprefix $(BUILDDIR)/,$(notdir $(OBJECTS)))

$(BUILDDIR)/%.o: $(LAUNCHDIR)/%.c
	mkdir -p $(BUILDDIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILDDIR)/%.o: $(SALEDIR)/%.c
	mkdir -p $(BUILDDIR)
	$(CC) $(CFLAGS) -c $< -o $@
>>>>>>> deroulement-vente

$(BUILDDIR)/%.o: $(SRCDIR)/%.c
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf $(BUILDDIR) $(TARGET)

<<<<<<< HEAD
rebuild: clean all

.PHONY: all clean rebuild
=======
rebuild: clean all
>>>>>>> deroulement-vente
