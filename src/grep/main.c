#include "grep.h"
#include "string_keeper.h"

int main(int argc, char *argv[]) {
  string_keeper pattens = init_keeper();

  const flags *parsed_flags = parse_flags(&(flags){0}, &pattens, argc, argv);
  if (!parsed_flags) return EXIT_ERROR;
  int result = process_files(argc, (const char **)argv, parsed_flags, &pattens);
  free_keeper(&pattens);
  return result;
}