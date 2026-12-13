#ifndef OBJ_H
#define OBJ_H
#include "structure.h"
int rmobj(const char *obj);
int clrdir(const char *cd);
int moveTo(char *oldpath, char *newpath);
int rstObj(SystemPaths *syspaths, const char* arg);
int createmd(ObjectAttr *obj , SystemPaths *syspaths);

#endif
