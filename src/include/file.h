#ifndef FILE_H
#define FILE_H
#include <stddef.h>
#include "structure.h"
int wrfile(ObjectAttr *obj, SystemPaths *syspaths ,const char *data);
int rdfile(int pfd, const char *objname,char *databuffer, size_t buffersize);
#endif
