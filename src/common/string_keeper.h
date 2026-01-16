#ifndef STRING_KEEPER_H
#define STRING_KEEPER_H

#include <stddef.h>

#define _STRING_ADD_ 100

typedef struct string_keeper {
  size_t string_count;

  char **strings_buff;
  char *buffer;

  size_t strings_buff_capacity;
  size_t buffer_capacity;
  size_t writed_buff_bytes;

} string_keeper;

/* Добавить строку в хранилище.
 * Возвращает 1 при успехе, 0 при ошибке (память не изменилась, хранилище
 * очищено).
 */
int keeper_add(string_keeper *ptr, const char *p_str);

/* Освободить все выделенные буферы и сбросить счётчики. */
void free_keeper(string_keeper *ptr);

static inline string_keeper init_keeper(void) {
  return (string_keeper){0};
}

#endif
