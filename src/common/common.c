#include "common.h"

#include <errno.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void vprint_errorf(const char *prog_name, const char *fmt, va_list ap) {
    fprintf(stderr, "%s: ", prog_name);
    vfprintf(stderr, fmt, ap);
    fputc('\n', stderr);
}

void print_errorf(const char *prog_name, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vprint_errorf(prog_name, fmt, ap);
    va_end(ap);
}

void *resize_buff(void **buff, size_t required_size, size_t *total_size) {
  if (!*total_size || required_size >= *total_size) {
    size_t final_size =
        *total_size ? (2 * (*total_size) + required_size)
                    : (required_size ? 4 * required_size : _STANDAR_BUFF_SIZE_);
    void *temp_block = realloc(*buff, final_size);
    if (!temp_block) {
      errno=ENOMEM;
      return NULL;
    }
    *buff = temp_block;
    *total_size = final_size;
  }
  return *buff;
}



long get_full_line(char **buffer, const char delim, size_t *buff_size,
                   FILE *restrict stream) {
  int ch;
  int saw_char = 0;
  long byte_count = 0;
  char *line = NULL;

  while ((ch = fgetc(stream)) != EOF && ch != delim) {
    saw_char = 1;
    line = resize_buff((void **)buffer, byte_count, buff_size);
    if (!line) {
      free(*buffer);
      *buffer = NULL;
      return EOF;
    }
    line[byte_count++] = (char)ch;
  }

  line = resize_buff((void **)buffer, byte_count + 10, buff_size);
  if (!line) {
    free(*buffer);
    *buffer = NULL;
    return EOF;
  }

  if (ch == delim || saw_char) {
    if (ch == delim) line[byte_count++] = delim;
    line[byte_count] = '\0';
    return byte_count;
  }
  line[byte_count] = '\0';
  return EOF;
}
