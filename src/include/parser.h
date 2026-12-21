#ifndef PARSER_H
#define PARSER_H
#include <stddef.h>
#include "structure.h"
int processPath(const char *suppliedPath,SystemPaths *syspaths,ObjectAttr *obj);
int mybaseName(char *dest, size_t destSize, const char *arg);
#endif
