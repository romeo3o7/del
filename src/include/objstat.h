#ifndef OBJSTAT_H
#define OBJSTAT_H
#include "structure.h"
int objtype(const char *path);
int createmdfile(ObjectAttr *obj, SystemPaths *syspaths);
int viewDir(char *path);
int objfdtype(int pdfd, char *name);
int findTrashCandidate(ObjectAttr *obj, SystemPaths *syspaths);
#endif
