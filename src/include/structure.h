#ifndef STRUCTURE_H
#define STRUCTURE_H

#include <limits.h>

typedef struct {
	char objmdfile       [NAME_MAX];
	char objmdPath       [PATH_MAX];
	char objTrashPath    [PATH_MAX];
	char objOriginalPath [PATH_MAX];
    char objectPath      [PATH_MAX];
    char newObjectPath   [PATH_MAX];
    char objectName      [NAME_MAX];
    char candidateName   [NAME_MAX];
} ObjectAttr;


typedef struct  {
	char trashPath       [PATH_MAX];
	char metaPath        [PATH_MAX];
	char homePath        [PATH_MAX];
} SystemPaths;

#endif
