#ifndef STRUCTURE_H
#define STRUCTURE_H

#include <linux/limits.h>
#include <stdio.h>
#include <errno.h>
#include <string.h>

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


#define ABORT_ITERATION_CLEAN(fd, var, val) \
{                                           \
	(var) = (val);          	            \
    close(fd);                              \
    continue;                               \
}

#define ABORT_ITERATION(var, val) \
{						    	  \
	(var) = (val);				  \
	continue; 			    	  \
}

#endif
