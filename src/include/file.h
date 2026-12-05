#ifndef FILE_H
#define FILE_H
#include "structure.h"
int readmdpath(const char *objmdPath,char *dest);
int createObjMDfile(ObjectAttr *obj , SystemPaths *syspaths);

#endif
