#ifndef OBJ_H
#define OBJ_H
#include "structure.h"
int rmobj(const char *obj);
int moveTOtrash(ObjectAttr *obj);
int rstObj(SystemPaths *syspaths, const char* arg);
int findCandidate(ObjectAttr *obj,SystemPaths *syspaths);

#endif
