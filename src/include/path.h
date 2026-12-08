#ifndef PATH_H
#define PATH_H
#include "structure.h"
#include <stddef.h>
int getsyspaths(SystemPaths *syspaths);
int nothome(const char *home, const char *path);
int baseName(char *dest, size_t destSize, const char *arg);
int processPath(const char *suppliedPath,SystemPaths *syspaths,ObjectAttr *obj);
#endif
