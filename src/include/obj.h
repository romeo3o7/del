#ifndef OBJ_H
#define OBJ_H
#include "structure.h"
int rmobj(const char *obj);
int viewDir(const char *cd);
int clrdir(const char *cd);
int objtype(const char *path);
int mvTotrash(ObjectAttr *obj);
int rstObj(SystemPaths *syspaths, const char* arg);
int findTrashCandidate(ObjectAttr *obj,SystemPaths *syspaths);

#endif
