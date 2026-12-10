#ifndef PATH_H
#define PATH_H
#include "structure.h"
#include <stddef.h>
int getsyspaths(SystemPaths *syspaths);
int processPath(const char *suppliedPath,SystemPaths *syspaths,ObjectAttr *obj);
#endif
