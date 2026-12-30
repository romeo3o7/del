#ifndef FILE_H
#define FILE_H
#include <stddef.h>
int wrfile(int pfd, const char *objname, const char *data);
int rdfile(int pfd, const char *objname, char *databuffer, size_t buffersize);
#endif
