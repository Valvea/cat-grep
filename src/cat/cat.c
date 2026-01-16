
#include "cat.h"

#include <errno.h>
#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"

#define _PROG_NAME_ "s21_cat"
#define MODE_STDIN "-"

static size_t number_line = 0;
static int have_empty = 0;
static int last_char_newline = 1;

static const char optstring[] = "bevEnstT";

static const struct option long_opts[] = {
    {"number-nonblank", no_argument, 0, 'b'},   // -b / --number-nonblank
    {"number", no_argument, 0, 'n'},            // -n / --number
    {"squeeze-blank", no_argument, 0, 's'},     // -s (GNU: --squeeze-blank)
    {"show-nonprinting", no_argument, 0, 'v'},  // -v / --show-nonprinting
    {"show-ends", no_argument, 0, 'E'},         // -E / --show-ends
    {"show-tabs", no_argument, 0, 'T'},         // -T / --show-tabs
    {"help", no_argument, 0, 1},                // --help
    {0, 0, 0, 0}};

static inline void enable_flag(int *flag) { *flag = 1; }

static void print_help(void) {
  fputs(
      "Usage: cat [OPTION]... [FILE]...\n"
      "Concatenate FILE(s) to standard output.\n"
      "\n"
      "With no FILE, or when FILE is -, read standard input.\n"
      "\n"
      "  -b, --number-nonblank    number nonempty output lines, overrides -n\n"
      "  -e                       equivalent to -vE\n"
      "  -E, --show-ends          display $ at end of each line\n"
      "  -n, --number             number all output lines\n"
      "  -s, --squeeze-blank      suppress repeated empty output lines\n"
      "  -t                       equivalent to -vT\n"
      "  -T, --show-tabs          display TAB characters as ^I\n"
      "  -v, --show-nonprinting   use ^ and M- notation, except for LFD and "
      "TAB\n"
      "      --help               display this help and exit\n"
      "\n"
      "Examples:\n"
      "  cat f - g  Output f's contents, then standard input, then g's "
      "contents.\n"
      "  cat        Copy standard input to standard output.\n",
      stdout);
}

/*-v: все непечатаемые байты (кроме \t/\n) превращаются в видимые
последовательности
(^A, ^?, M-...),а пробелы и прочие печатаемые символы выводятся как есть.*/
static void print_control(unsigned char c) {
  if (c >= METABIT) {
    fputs("M-", stdout);
    c &= 0x7F;
  }
  if (c == TAB || c == NEW_LINE) {
    putchar(c);
  } else if (c < SPACE) {
    putchar('^');
    putchar(c + '@');
  } else if (c == DEL) {
    fputs("^?", stdout);
  } else {
    putchar(c);
  }
}

/*Реализует поведение -e -E -t -T*/
static void print_char(unsigned char c, const cat_flags *flags) {
  switch (c) {
    case TAB: {
      if (flags->show_tabs)
        fputs("^I", stdout);
      else
        putchar(c);
    } break;
    case NEW_LINE: {
      if (flags->show_ends) {
        putchar('$');
        putchar(NEW_LINE);
      } else
        putchar(c);
    } break;
    default:
      if (flags->show_controls)
        print_control(c);
      else
        putchar(c);
  }
}

cat_flags *parse_flags(cat_flags *templ_flags, int argc, char *argv[]) {
  opterr = 0;
  int opt;
  while ((opt = getopt_long(argc, argv, optstring, long_opts, NULL)) !=
         -1) {
    switch (opt) {
      case 's':
        enable_flag(&templ_flags->squeeze_blank);
        break;
      case 'v':
        enable_flag(&templ_flags->show_controls);
        break;
      case 'n':
        enable_flag(&templ_flags->number_lines);
        break;
      case 'b':
        enable_flag(&templ_flags->number_nonblank);
        break;
      case 'E':
        enable_flag(&templ_flags->show_ends);
        break;
      case 'T':
        enable_flag(&templ_flags->show_tabs);
        break;
      case 'e': {
        enable_flag(&templ_flags->show_ends);
        enable_flag(&templ_flags->show_controls);
      } break;
      case 't': {
        enable_flag(&templ_flags->show_tabs);
        enable_flag(&templ_flags->show_controls);
      } break;
      case 1: {
        print_help();
        exit(0);
      } break;
      case '?': {
        if (optopt) {
          print_errorf(_PROG_NAME_,
                       "invalid option -- '%c'\n"
                       "Try 's21_cat --help' for more information.",
                       optopt);
        } else {
          print_errorf(_PROG_NAME_,
                       "unrecognized option '%s'\n"
                       "Try 's21_cat --help' for more information.",
                       argv[optind - 1]);
        }
      }
        return NULL;
      default:
        return templ_flags;
    }
  }

  return templ_flags;
}

static void print_cat_line(const char *text, size_t text_len,
                           const cat_flags *flags) {
  int procces_line = 1;
  int print_all_lns = flags->number_nonblank ? 0 : 1;
  const char *end_line = memchr(text, NEW_LINE, text_len);
  size_t str_len_without_n = end_line ? (size_t)(end_line - text) : text_len;
  int empty_string = str_len_without_n ? 0 : 1;

  if (flags->squeeze_blank) procces_line = !empty_string || !have_empty ? 1 : 0;

  if (procces_line) {
    if (last_char_newline && (flags->number_lines || flags->number_nonblank)) {
      if (print_all_lns || !empty_string)
        fprintf(stdout, "%6zu\t", ++number_line);
    }
    for (size_t id_c = 0; id_c < str_len_without_n; id_c++) {
      print_char((unsigned char)text[id_c], flags);
    }
    if (end_line) print_char(NEW_LINE, flags);
  }

  if (last_char_newline) have_empty = empty_string;

  last_char_newline = end_line ? 1 : 0;
}

static int process_file(char **bufer, const char *filename,
                        const cat_flags *flags) {
  FILE *file =
      strcmp(filename, MODE_STDIN) != 0 ? fopen(filename, "rb") : stdin;
  if (!file) {
    print_errorf(_PROG_NAME_, "'%s': %s", filename, strerror(errno));
    return EXIT_FAILURE;
  }

  size_t line_size = 0;
  long writed_bytes = 0;

  while ((writed_bytes = get_full_line(bufer, NEW_LINE, &line_size, file)) !=
         EOF) {
    print_cat_line(*bufer, (size_t)writed_bytes, flags);
  }

  int had_err = ferror(file);
  int saw_eof = feof(file);

  if (file != stdin) fclose(file);

  if (had_err) {
    print_errorf(_PROG_NAME_, "'%s': %s", filename, strerror(errno));
    return EXIT_FAILURE;
  }

  return saw_eof ? EXIT_SUCCESS : EXIT_FAILURE;
}

int process_files(int argc, const char **argv, const cat_flags *flags) {
  if (!flags) return EXIT_FAILURE;

  int status = EXIT_SUCCESS;
  char *buffer = NULL;

  size_t files_number = (size_t)argc - optind;
  if (!files_number) {
    status = process_file(&buffer, MODE_STDIN, flags);
  } else {
    for (size_t f_idx = 0; f_idx < files_number; f_idx++) {
      const char *filename = argv[f_idx + optind];
      status = process_file(&buffer, filename, flags);
      if (status == EXIT_FAILURE) break;
    }
  }
  free(buffer);

  return status;
}
