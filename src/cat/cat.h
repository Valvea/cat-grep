#ifndef CAT_H
#define CAT_H

typedef struct cat_flags {
  int show_ends;
  int show_tabs;
  int number_lines;
  int number_nonblank;
  int squeeze_blank;
  int show_controls;

} cat_flags;

cat_flags *parse_flags(cat_flags *templ_flags, int argc, char *argv[]);
int process_files(int argc, const char **argv, const cat_flags *flags);

#endif