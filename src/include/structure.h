#ifndef STRUCTURE_H
#define STRUCTURE_H

#include <linux/limits.h>

typedef struct {
    char objectName      [NAME_MAX];
    char objectPath      [PATH_MAX];
	char trashName       [NAME_MAX];
	char newObjectPath   [PATH_MAX];
	char mdfilepath      [PATH_MAX];
} ObjectAttr;


typedef struct  {
	char trashPath       [PATH_MAX];
	char metaPath        [PATH_MAX];
	char homePath        [PATH_MAX];
} SystemPaths;

#endif
