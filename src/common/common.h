
#ifndef COMMON_H
#define COMMON_H

#include <stddef.h>
#include <stdio.h>
#include <stdarg.h>

#define _STANDAR_BUFF_SIZE_ 4096

#define SYMBOLS_COUNT 5

typedef enum {
  TAB = 9,
  SPACE = 32,
  METABIT = 128,
  NEW_LINE = 10,
  DEL = 127
} SYMBOLS_CODE;

void print_errorf(const char *prog_name, const char *fmt, ...);
void vprint_errorf(const char *prog_name, const char *fmt, va_list ap);
void *resize_buff(void **buff, size_t required_size, size_t *total_size);
long get_full_line(char **buffer, const char delim, size_t *buff_size,
                   FILE *restrict stream);

#endif