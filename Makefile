CC      = gcc
CFLAGS  = -Wall -Wextra -Wshadow -std=c11 -g -MMD -Iglad/include $(shell pkg-config --cflags sdl3)
LDLIBS  = $(shell pkg-config --libs sdl3) -ldl -lm
SRCS    = main.c audio.c gfx.c text.c particles.c game.c glad/src/glad.c
OBJS    = $(SRCS:.c=.o)

pong.elf: $(OBJS)
	$(CC) $(OBJS) -o pong.elf $(LDLIBS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f pong.elf $(OBJS) $(OBJS:.o=.d)

-include $(OBJS:.o=.d)