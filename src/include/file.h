#ifndef FILE_H
#define FILE_H
#include <stddef.h>
#include "structure.h"
int createmdfile(ObjectAttr *obj);
int parsemdfile(const char *objmdPath,char *pathbuff, size_t pathbuffsize);
#endif
