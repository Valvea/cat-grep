CC       := gcc
CSTD     := -std=c11
WARNINGS := -Wall -Wextra -Werror -Wpedantic
OPT      := -O2
DEBUG_FLAGS := -O0 -g
SANITIZE_FLAGS := -fsanitize=address

CFLAGS   := $(CSTD) $(WARNINGS) $(OPT)
CPPFLAGS := -I. -I../common

TARGET := s21_cat
SRCS   := cat.c main.c ../common/common.c
OBJS   := $(SRCS:.c=.o)

.PHONY: all clean rebuild debug asan

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $(CPPFLAGS) $^ -o $@

%.o: %.c
	$(CC) $(CFLAGS) $(CPPFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)

rebuild: clean all

debug: CFLAGS := $(CSTD) $(WARNINGS) $(DEBUG_FLAGS)
debug: clean $(TARGET)

asan: CFLAGS := $(CSTD) $(WARNINGS) $(DEBUG_FLAGS) $(SANITIZE_FLAGS)
asan: clean $(TARGET)

format:
	clang-format  -style=file:../../materials/linters/.clang-format -i *.c *.h

cppcheck:
	cppcheck *.c *.h --enable=all --suppress=missingIncludeSystem
