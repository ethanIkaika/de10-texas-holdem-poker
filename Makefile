CC = gcc
CFLAGS = -Wall -Wextra -O2 -std=c11 -Iinclude

SRC = \
	src/main.c \
	src/poker.c \
	src/hal_console.c

OUT = poker_console

all: $(OUT)

$(OUT): $(SRC)
	$(CC) $(CFLAGS) -o $(OUT) $(SRC)

clean:
	rm -f $(OUT)
