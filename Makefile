all:
	gcc -std=c99 -Wall -Werror -g -o bin/main src/platform_wayland.c src/graphics.c src/main.c lib/xdg-shell-protocol.c -lwayland-client -lm -I include -D_POSIX_C_SOURCE=200809L
clean:
	rm -rf bin/*

