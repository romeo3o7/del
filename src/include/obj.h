#ifndef OBJ_H
#define OBJ_H
#include "structure.h"
int rmobj(const char *obj);
int rstObj(SystemPaths *syspaths, const char* arg);
int moveTOtrash(ObjectAttr *obj,SystemPaths *syspaths);

#endif
