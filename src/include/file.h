#ifndef FILE_H
#define FILE_H
#include <stddef.h>
#include "structure.h"
int rdfile(const char *objpath,char *databuffer, size_t buffersize);
int wrfile(const char *objpath, const char *data);
#endif
