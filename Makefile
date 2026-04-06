CC = gcc
CFLAGS = -Wall -Wextra -O2 -std=c11 -Iinclude

# Console build
CONSOLE_SRC = \
	src/main.c \
	src/poker.c \
	src/hal_console.c

# DE10 build
DE10_SRC = \
	src/main.c \
	src/poker.c \
	src/hal_de10.c \
	src/lcd.c

CONSOLE_OUT = poker_console
DE10_OUT = poker_de10

# Default build
all: $(CONSOLE_OUT)

$(CONSOLE_OUT): $(CONSOLE_SRC)
	$(CC) $(CFLAGS) -o $(CONSOLE_OUT) $(CONSOLE_SRC)

$(DE10_OUT): $(DE10_SRC)
	$(CC) $(CFLAGS) -o $(DE10_OUT) $(DE10_SRC)

clean:
	rm -f $(CONSOLE_OUT) $(DE10_OUT)