CC      ?= cc
CFLAGS  ?= -std=c11 -Wall -Wextra -Wpedantic -O2
DEPFLAGS = -MMD -MP
SRC      = $(wildcard src/*.c)
OBJ      = $(SRC:.c=.o)
DEP      = $(OBJ:.o=.d)
BIN      = ssg

POSTS   ?= posts
OUT     ?= dist
ASSETS  ?= assets

.PHONY: all build serve clean

all: $(BIN)

$(BIN): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $(OBJ)

src/%.o: src/%.c
	$(CC) $(CFLAGS) $(DEPFLAGS) -c -o $@ $<

# Rebuild an object when any header it includes changes.
-include $(DEP)

# Regenerate the site into $(OUT).
build: $(BIN)
	./$(BIN) -i $(POSTS) -o $(OUT) -a $(ASSETS)

# Preview locally at http://localhost:8000
serve: build
	cd $(OUT) && python3 -m http.server 8000

clean:
	rm -f $(OBJ) $(DEP) $(BIN)
	rm -rf $(OUT)
