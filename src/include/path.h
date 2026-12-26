#ifndef PATH_H
#define PATH_H
#include "structure.h"
int getfdpath(int fd, char *dest, size_t destsize);
int mybasename(const char *path, char *dest, size_t destsize);
int processPath(const char *path, ObjectAttr *obj, const SystemPaths *syspaths);
#endif

