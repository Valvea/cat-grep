#ifndef GREP_H
#define GREP_H

#include <regex.h>
#include <stddef.h>

#include "string_keeper.h"

typedef struct flags {
  int pattern;                             // -e
  int ignore_case;                         // -i
  int invert;                              // -v
  int output_count_mathces_lines;          // -c
  int output_only_mathces_flnames;         // -l
  int output_number_lines;                 // -n
  int output_matches_lines_wihout_flname;  // -h
  int suppress_error;                      // -s
  int patterns_from_file;                  // -f
  int output_only_mathces_sublines;        // -o

} flags;

enum { EXIT_MATCH_FOUND = 0, EXIT_NO_MATCH = 1, EXIT_ERROR = 2 };

typedef struct file_info {
  long writed_bytes;
  int multiple_files;
  const char *filename;
  char **buff_line;
  size_t buff_size;
  const regex_t *re_s;
  const string_keeper *patterns_ptr;
  size_t n_line;
  size_t count_matched_lines;
  const flags *fls;

} file_info;

flags *parse_flags(flags *templ_flags, string_keeper *patterns_ptr, int argc,
                   char *argv[]);
int process_files(int argc, const char **argv, const flags *fls,
                  const string_keeper *patterns_ptr);

#endif
