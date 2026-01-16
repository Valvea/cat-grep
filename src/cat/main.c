#include "cat.h"

int main(int argc, char *argv[]) {
  const cat_flags *flags = parse_flags(&(cat_flags){0}, argc, argv);
  if (!flags) return 1;

  return process_files(argc, (const char **)argv, flags);
}