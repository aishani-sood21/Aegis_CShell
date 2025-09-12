#ifndef REVEAL_H
#define REVEAL_H


char* extend_path(const char* path);

// Compare function for qsort
int compare(const void *a, const void *b);

void reveal_command(int argc, char *argv[]);

#endif
