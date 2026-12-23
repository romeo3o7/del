#ifndef PATH_H
#define PATH_H
#include "structure.h"
#include <stddef.h>
int processPath(const char *path, ObjectAttr *obj);
int mybasename(const char *path, char *dest, size_t destsize);
#endif

