all: $(patsubst src/%.c,bin/%,$(wildcard src/emperor*.c src/cocoon.c))

bin/%: src/%.c src/common.c src/common.h ; gcc -Wall -Wextra -fstack-protector-strong -o $@ $< src/common.c
