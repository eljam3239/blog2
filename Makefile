CC      ?= cc
CFLAGS  ?= -std=c11 -Wall -Wextra -Wpedantic -O2
SRC      = $(wildcard src/*.c)
OBJ      = $(SRC:.c=.o)
BIN      = ssg

POSTS   ?= posts
OUT     ?= dist
ASSETS  ?= assets

.PHONY: all build serve clean

all: $(BIN)

$(BIN): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $(OBJ)

src/%.o: src/%.c
	$(CC) $(CFLAGS) -c -o $@ $<

# Regenerate the site into $(OUT).
build: $(BIN)
	./$(BIN) -i $(POSTS) -o $(OUT) -a $(ASSETS)

# Preview locally at http://localhost:8000
serve: build
	cd $(OUT) && python3 -m http.server 8000

clean:
	rm -f $(OBJ) $(BIN)
	rm -rf $(OUT)
