
#include "string_keeper.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"



void free_keeper(string_keeper *ptr) {
  free(ptr->strings_buff);
  free(ptr->buffer);
  ptr->strings_buff = NULL;
  ptr->buffer = NULL;
  ptr->strings_buff_capacity = 0;
  ptr->buffer_capacity = 0;
  ptr->writed_buff_bytes = 0;
  ptr->string_count = 0;
}

int keeper_add(string_keeper *ptr, const char *p_str) {
  size_t need_bytes =
      (ptr->string_count + _STRING_ADD_) * sizeof(*(ptr->strings_buff));
  if (!resize_buff((void **)&(ptr->strings_buff), need_bytes,
                   &(ptr->strings_buff_capacity))) {
    free_keeper(ptr);
    return 0;
  }

  size_t len = strlen(p_str) + 1;
  char *old_buff = ptr->buffer;
  if (!resize_buff((void **)&(ptr->buffer), ptr->writed_buff_bytes + len,
                   &(ptr->buffer_capacity))) {
    free_keeper(ptr);
    return 0;
  }

  if (old_buff && old_buff != ptr->buffer) {
    ptrdiff_t shift = ptr->buffer - old_buff;
    for (size_t i = 0; i < ptr->string_count; i++) {
      ptr->strings_buff[i] = ptr->strings_buff[i] + shift;
    }
  }

  memcpy(ptr->buffer + ptr->writed_buff_bytes, p_str, len);
  ptr->strings_buff[ptr->string_count++] =
      ptr->buffer + ptr->writed_buff_bytes;
  ptr->writed_buff_bytes += len;

  return 1;
}
