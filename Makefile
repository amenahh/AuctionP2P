# Compiler settings
CC = gcc
CFLAGS = -Wall -Wextra -pedantic -I./src/headers
LDFLAGS = 
TARGET = myprogram

# Source files
SRC_DIR = src/launch
SRCS = $(wildcard $(SRC_DIR)/*.c)
OBJS = $(SRCS:.c=.o)

# Header files
HEADER_DIR = src/headers

# For debugging (add -g to CFLAGS when running 'make debug')
DEBUG_CFLAGS = -g

.PHONY: all clean debug

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $(TARGET) $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

debug: CFLAGS += $(DEBUG_CFLAGS)
debug: clean all

clean:
	rm -f $(OBJS) $(TARGET)