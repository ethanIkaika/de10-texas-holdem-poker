CC = gcc

# Use gnu99 for DE10 compatibility (fixes your error)
CFLAGS = -Wall -Wextra -O2 -std=gnu99 -Iinclude

# Source files for console version
CONSOLE_SRC = \
	src/main.c \
	src/poker.c \
	src/hal_console.c

# Source files for DE10 board version
DE10_SRC = \
	src/main.c \
	src/poker.c \
	src/hal_de10.c \
	src/lcd.c

# Output executables
CONSOLE_OUT = poker_console
DE10_OUT = poker_de10

# Default target (console)
all: $(CONSOLE_OUT)

# Build console version
$(CONSOLE_OUT): $(CONSOLE_SRC)
	$(CC) $(CFLAGS) -o $(CONSOLE_OUT) $(CONSOLE_SRC)

# Build DE10 version
poker_de10: $(DE10_SRC)
	$(CC) $(CFLAGS) -o $(DE10_OUT) $(DE10_SRC)

# Clean build files
clean:
	rm -f $(CONSOLE_OUT) $(DE10_OUT)