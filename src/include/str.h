#ifndef STR_H
#define STR_H
#include "structure.h"
int getsyspaths(SystemPaths *syspaths);
int nothome(const char *home, const char *path);
int baseName(char *dest, size_t destSize, char *arg);
int catStrings(char *dest, size_t destSize, const char *s1, const char *s2);

#endif
