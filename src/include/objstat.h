#ifndef OBJSTAT_H
#define OBJSTAT_H
#include "structure.h"
#include <stdio.h>
int objtype(const char *path);
int viewDir(const char *path);
off_t objsize(const char *path);
int findTrashCandidate(ObjectAttr *obj,SystemPaths *syspaths);
#endif
