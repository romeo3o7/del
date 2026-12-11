#ifndef OBJSTAT_H
#define OBJSTAT_H
#include "structure.h"
int objtype(const char *path);
int findTrashCandidate(ObjectAttr *obj,SystemPaths *syspaths);
int viewDir(const char *path);
#endif
