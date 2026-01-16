
#include "grep.h"

#include <errno.h>
#include <getopt.h>
#include <regex.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"
#include "string_keeper.h"

#define _PROG_NAME_ "s21_grep"
#define MODE_STDIN "-"

static const char optstring[] = "e:f:ivclnhso";

static const struct option long_opts[] = {
    {"regexp", required_argument, 0, 'e'},        // -e / --regexp
    {"file", required_argument, 0, 'f'},          // -f / --file
    {"ignore-case", no_argument, 0, 'i'},         // -i / --ignore-case
    {"invert-match", no_argument, 0, 'v'},        // -v / --invert-match
    {"count", no_argument, 0, 'c'},               // -c / --count
    {"files-with-matches", no_argument, 0, 'l'},  // -l / --files-with-matches
    {"line-number", no_argument, 0, 'n'},         // -n / --line-number
    {"no-filename", no_argument, 0, 'h'},         // -h / --no-filename
    {"no-messages", no_argument, 0, 's'},         // -s / --no-messages
    {"only-matching", no_argument, 0, 'o'},       // -o / --only-matching
    {"help", no_argument, 0, 1},
    {0, 0, 0, 0}};

static inline void enable_flag(int *flag) { *flag = 1; }

static void print_help(void) {
  fputs(
      "Usage: grep [OPTION]... PATTERNS [FILE]...\n"
      "Search for PATTERNS in each FILE.\n"
      "\n"
      "  -e, --regexp=PATTERN        use PATTERN for matching\n"
      "  -f, --file=FILE             take PATTERNs from FILE\n"
      "  -i, --ignore-case           ignore case distinctions\n"
      "  -v, --invert-match          select non-matching lines\n"
      "  -c, --count                 print only a count of matching lines per "
      "file\n"
      "  -l, --files-with-matches    print only names of FILEs with matches\n"
      "  -n, --line-number           print line number with output lines\n"
      "  -h, --no-filename           suppress the file name prefix on output\n"
      "  -s, --no-messages           suppress error messages\n"
      "  -o, --only-matching         show only the matching part of lines\n"
      "      --help                  display this help and exit\n",
      stdout);
}

static void print_error(const flags *fls, const char *fmt, ...) {
  if (fls && !fls->suppress_error) {
    va_list ap;
    va_start(ap, fmt);
    vprint_errorf(_PROG_NAME_, fmt, ap);
    va_end(ap);
  }
}

static int add_patterns_from_file(const flags *fls, string_keeper *ptr,
                                  const char *filename) {
  char *pattern_line = NULL;
  size_t line_size = 0;

  FILE *file = fopen(filename, "rb");
  if (!file) {
    print_error(fls, "'%s': %s", filename, strerror(errno));
    return 0;
  }

  while (get_full_line(&pattern_line, NEW_LINE, &line_size, file) != EOF &&
         pattern_line) {
    pattern_line[strcspn(pattern_line, "\n\r")] = '\0';
    if (!keeper_add(ptr, pattern_line)) {
      fclose(file);
      free(pattern_line);
      errno = ENOMEM;
      print_error(fls, ":keeper_add %s", strerror(errno));
      return 0;
    }
  }

  int had_err = ferror(file);

  fclose(file);

  if (had_err) {
    free(pattern_line);
    print_error(fls, "'%s': %s", filename, strerror(errno));
    return 0;
  }
  free(pattern_line);
  return 1;
}

static int get_regcomp_flags(const flags *opts) {
  int cflags = REG_NEWLINE | REG_EXTENDED;

  if (opts->ignore_case) cflags |= REG_ICASE;

  if (!opts->output_only_mathces_sublines) cflags |= REG_NOSUB;

  return cflags;
}

flags *parse_flags(flags *templ_flags, string_keeper *patterns_ptr, int argc,
                   char *argv[]) {
  opterr = 0;
  int opt;
  while ((opt = getopt_long(argc, argv, optstring, long_opts, NULL)) != -1) {
    switch (opt) {
      case 'i':
        enable_flag(&templ_flags->ignore_case);
        break;
      case 'o':
        enable_flag(&templ_flags->output_only_mathces_sublines);
        break;
      case 'v':
        enable_flag(&templ_flags->invert);
        break;
      case 'n':
        enable_flag(&templ_flags->output_number_lines);
        break;
      case 'c':
        enable_flag(&templ_flags->output_count_mathces_lines);
        break;
      case 's':
        enable_flag(&templ_flags->suppress_error);
        break;
      case 'l':
        enable_flag(&templ_flags->output_only_mathces_flnames);
        break;
      case 'e': {
        enable_flag(&templ_flags->pattern);
        if (!keeper_add(patterns_ptr, optarg)) {
          print_error(templ_flags, "keeper_add: %s", strerror(errno));
          return NULL;
        }
      } break;
      case 'f': {
        enable_flag(&templ_flags->patterns_from_file);
        if (!add_patterns_from_file(templ_flags, patterns_ptr, optarg))
          return NULL;
      } break;
      case 'h': {
        enable_flag(&templ_flags->output_matches_lines_wihout_flname);
      } break;
      case 1: {
        print_help();
        exit(EXIT_SUCCESS);
      } break;
      case '?': {
        if (optopt) {
          print_error(templ_flags,
                      "invalid option -- '%c'\n"
                      "Usage: " _PROG_NAME_
                      " [OPTION]... PATTERNS [FILE]...\n"
                      "Try '" _PROG_NAME_ " --help' for more information.",
                      optopt);
        } else {
          print_error(templ_flags,
                      "unrecognized option '%s'\n"
                      "Usage: " _PROG_NAME_
                      " [OPTION]... PATTERNS [FILE]...\n"
                      "Try '" _PROG_NAME_ " --help' for more information.",
                      argv[optind - 1]);
        }
      }
        return NULL;
      default:
        return templ_flags;
    }
  }

  if (templ_flags->output_only_mathces_flnames ||
      templ_flags->output_count_mathces_lines)
    templ_flags->output_only_mathces_sublines = 0;

  if (!patterns_ptr->string_count) {
    if (optind < argc) {
      if (!keeper_add(patterns_ptr, argv[optind])) {
        print_error(templ_flags, "keeper_add: %s", strerror(errno));
        return NULL;
      }
      optind++;
    } else {
      // нет ни -e, ни -f, и позиционного PATTERN тоже нет → ошибка
      print_errorf("Usage: " _PROG_NAME_,
                   " [OPTION]... PATTERNS [FILE]..."
                   "Try '" _PROG_NAME_ " --help' for more information.\n");
      return NULL;
    }
  }
  return templ_flags;
}

static void print_line(const file_info *info) {
  const char *filename = "";
  const char *file_delim = "";
  char line_prefix[64] = "";

  if (info->multiple_files && !info->fls->output_matches_lines_wihout_flname) {
    filename = info->filename;
    file_delim = ":";
  }

  if (info->fls->output_number_lines) {
    snprintf(line_prefix, sizeof(line_prefix), "%zu:", info->n_line);
  }

  fprintf(stdout, "%s%s%s", filename, file_delim, line_prefix);
  fwrite(*info->buff_line, 1, (size_t)info->writed_bytes, stdout);
  if (info->fls->output_only_mathces_sublines) fputc(NEW_LINE, stdout);
}

static int compare_matches(const void *a, const void *b) {
  const regmatch_t *first = a, *second = b;
  if (first->rm_so < second->rm_so) return -1;
  if (first->rm_so > second->rm_so) return 1;
  if (first->rm_eo > second->rm_eo)
    return -1;  // при равном старте длиннее вперёд
  if (first->rm_eo < second->rm_eo) return 1;
  return 0;
}

static int print_matches_sublines(file_info *data) {
  char *old_ptr = *data->buff_line;
  char *sub_line = *data->buff_line;
  long last_bytes = data->writed_bytes;
  regmatch_t match;
  regmatch_t *matches = NULL;
  size_t total_matches = 0;
  size_t total_size_matches = 0;

  for (size_t patt_pos = 0; patt_pos < data->patterns_ptr->string_count;
       patt_pos++) {
    while (regexec(&data->re_s[patt_pos], sub_line, 1, &match, 0) == 0) {
      size_t start = match.rm_so;
      size_t end = match.rm_eo;
      if (end == start)
        sub_line++;
      else {
        if (!resize_buff((void **)&matches,
                         (total_matches + 1) * sizeof(*matches),
                         &total_size_matches)) {
          print_error(data->fls, " print_matches_sublines: %s\n",
                      strerror(errno));
          free(matches);
          return EXIT_FAILURE;
        }
        match.rm_so = &sub_line[start] - old_ptr;
        match.rm_eo = &sub_line[end] - old_ptr;
        matches[total_matches++] = match;
        sub_line += end;
      }
    }
    sub_line = old_ptr;
  }
  if (matches) {
    qsort(matches, total_matches, sizeof(*matches), compare_matches);
    regoff_t last_offset = 0;

    for (size_t match_id = 0; match_id < total_matches; match_id++) {
      if (matches[match_id].rm_so >= last_offset) {
        *data->buff_line = old_ptr + matches[match_id].rm_so;
        data->writed_bytes =
            (long)(matches[match_id].rm_eo - matches[match_id].rm_so);
        print_line(data);
        last_offset = matches[match_id].rm_eo;
      }
    }
    free(matches);
  }
  *data->buff_line = old_ptr;
  data->writed_bytes = last_bytes;
  return EXIT_SUCCESS;
}

static int process_file(file_info *data) {
  FILE *file = strcmp(data->filename, MODE_STDIN) != 0
                   ? fopen(data->filename, "rb")
                   : stdin;
  if (!file) {
    print_error(data->fls, "'%s': %s", data->filename, strerror(errno));
    return EXIT_ERROR;
  }

  int matched = 0;
  int error_match = 2;
  int reg_match = REG_NOMATCH;
  int had_match = 0;

  while ((data->writed_bytes = get_full_line(data->buff_line, NEW_LINE,
                                             &data->buff_size, file)) != EOF) {
    if (data->writed_bytes > 0 &&
        (*data->buff_line)[data->writed_bytes - 1] != NEW_LINE) {
      (*data->buff_line)[data->writed_bytes++] = NEW_LINE;
      (*data->buff_line)[data->writed_bytes] = '\0';
    }
    data->n_line++;
    for (size_t templ = 0; templ < data->patterns_ptr->string_count; templ++) {
      reg_match = regexec(&data->re_s[templ], *data->buff_line, 0, NULL, 0);
      matched = reg_match == 0 ? 1 : reg_match == REG_NOMATCH ? 0 : error_match;
      if (matched == error_match) {
        char buf[256];
        regerror(reg_match, &data->re_s[templ], buf, sizeof(buf));
        print_error(data->fls, " regexec error: %s\n", buf);
        return 2;
      }

      if (matched) break;
    }

    if (data->fls->invert) matched = !matched;

    if (matched) {
      had_match = 1;
      if (data->fls->output_only_mathces_flnames) {
        fprintf(stdout, "%s\n", data->filename);
        break;
      } else if (data->fls->output_count_mathces_lines)
        data->count_matched_lines++;
      else {
        if (data->fls->output_only_mathces_sublines) {
          if (print_matches_sublines(data) != EXIT_SUCCESS) {
            if (file != stdin) fclose(file);
            return EXIT_ERROR;
          }
        } else {
          print_line(data);
        }
      }
    }
  }

  if (data->fls->output_count_mathces_lines &&
      !data->fls->output_only_mathces_flnames) {
    if (data->multiple_files && !data->fls->output_matches_lines_wihout_flname)
      fprintf(stdout, "%s:%zu\n", data->filename, data->count_matched_lines);
    else
      fprintf(stdout, "%zu\n", data->count_matched_lines);
  }

  int had_err = ferror(file);
  int saw_eof = feof(file);

  if (file != stdin) fclose(file);

  if (had_err) {
    print_error(data->fls, "'%s': %s", data->filename, strerror(errno));
    return EXIT_ERROR;
  }

  if (!saw_eof && !data->fls->output_only_mathces_flnames) return EXIT_ERROR;

  return had_match ? EXIT_MATCH_FOUND : EXIT_NO_MATCH;
}

int process_files(int argc, const char **argv, const flags *fls_,
                  const string_keeper *patterns_ptr_) {
  if (!fls_) return EXIT_FAILURE;

  int status = EXIT_NO_MATCH;
  char *buffer = NULL;
  size_t buff_size = 0;

  file_info data = {.writed_bytes = 0,
                    .multiple_files = 0,
                    .filename = NULL,
                    .buff_line = &buffer,
                    .buff_size = buff_size,
                    .re_s = NULL,
                    .patterns_ptr = patterns_ptr_,
                    .n_line = 0,
                    .count_matched_lines = 0,
                    .fls = fls_};

  regex_t *re = malloc(patterns_ptr_->string_count * sizeof(*re));
  if (!re) {
    errno = ENOMEM;
    print_error(fls_, "error regcomp : %s", strerror(errno));
    return EXIT_ERROR;
  }

  int cflags = get_regcomp_flags(fls_);

  for (size_t patrn = 0; patrn < patterns_ptr_->string_count; patrn++) {
    int rc = regcomp(&re[patrn], patterns_ptr_->strings_buff[patrn], cflags);
    if (rc != 0) {
      char errbuf[256];
      regerror(rc, &re[patrn], errbuf, sizeof(errbuf));
      for (size_t i = 0; i < patrn; i++) regfree(&re[i]);
      free(re);
      print_error(fls_, "error regcomp : %s", errbuf);
      return EXIT_ERROR;
    }
  }

  data.re_s = re;

  size_t files_number = (size_t)argc - optind;
  data.multiple_files = files_number > 1 ? 1 : 0;

  if (!files_number) {
    data.n_line = 0;
    data.count_matched_lines = 0;
    data.filename = MODE_STDIN;
    int rc = process_file(&data);
    status = (rc == EXIT_ERROR) ? EXIT_ERROR : rc;
  } else {
    for (size_t f_idx = 0; f_idx < files_number; f_idx++) {
      data.n_line = 0;
      data.count_matched_lines = 0;
      data.filename = argv[f_idx + optind];
      int rc = process_file(&data);
      if (rc == EXIT_ERROR) {
        status = EXIT_ERROR;
        break;
      }
      if (rc == EXIT_MATCH_FOUND) status = EXIT_MATCH_FOUND;
    }
  }

  free(buffer);
  for (size_t patrn = 0; patrn < patterns_ptr_->string_count; patrn++)
    regfree(&re[patrn]);
  free(re);

  return status;
}
