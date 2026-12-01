ifeq ($(OS),Windows_NT)
    OUTPUT = minigit.exe
    RM     = del /Q
else
    OUTPUT = minigit
    RM     = rm -f
endif

CC     = gcc
CFLAGS = -Wall -Wextra -std=c99 -g
SRCS   = main.c repo.c utils.c stage.c commit.c diff.c revert.c status.c
OBJS   = $(SRCS:.c=.o)
HDRS   = repo.h utils.h stage.h commit.h diff.h revert.h status.h

.PHONY: all clean

all: $(OUTPUT)

$(OUTPUT): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.c $(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	$(RM) $(OBJS) $(OUTPUT)
