#ifndef STRUCTURE_H
#define STRUCTURE_H

#include <linux/limits.h>
#include <stddef.h>

//typedef struct {
//    char objname	[NAME_MAX];
//    char objpath    [PATH_MAX];
//	char objtshpath [PATH_MAX];
//	char objmdpath  [PATH_MAX];
//} ObjectAttr;

typedef struct
{
	int pfd;
	int objtype;
	char objname    [NAME_MAX];
	char objpath    [PATH_MAX];
	char objtshpath [PATH_MAX];
	char objmdpath  [PATH_MAX];
} ObjectAttr;

typedef struct  {
	char trashPath [PATH_MAX];
	char metaPath  [PATH_MAX];
	char homePath  [PATH_MAX];
	size_t homelen;
} SystemPaths;

#endif
