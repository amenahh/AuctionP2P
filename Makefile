# Compiler and flags
CC = gcc
CFLAGS = -Wall -Wextra -g -I./src/headers -I./src/headers/structs

# Source files
SRCDIR = src/launch
BUILDDIR = build
SOURCES = $(SRCDIR)/main.c $(SRCDIR)/network.c $(SRCDIR)/peers.c $(SRCDIR)/struct_mess.c

# Object files
OBJECTS = $(patsubst $(SRCDIR)/%.c, $(BUILDDIR)/%.o, $(SOURCES))

# Executable name
TARGET = auctionP2P

# Default rule
all: $(TARGET)

# Linking
$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) -o $@ $^

# Compilation
$(BUILDDIR)/%.o: $(SRCDIR)/%.c
	mkdir -p $(BUILDDIR)
	$(CC) $(CFLAGS) -c $< -o $@

# Clean up
clean:
	rm -rf $(BUILDDIR) $(TARGET)

# Rebuild from scratch
rebuild: clean all