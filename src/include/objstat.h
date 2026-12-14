#ifndef OBJSTAT_H
#define OBJSTAT_H
#include "structure.h"
#include <stdio.h>
int objtype(const char *path);
int viewDir(char *path);
int findTrashCandidate(ObjectAttr *obj,SystemPaths *syspaths);
#endif
