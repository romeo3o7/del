#ifndef STRUCTURE_H
#define STRUCTURE_H

#include <linux/limits.h>
#include <stdio.h>
#include <errno.h>
#include <string.h>

#include <stddef.h>
#include <fcntl.h>
#include <unistd.h>
#include <linux/openat2.h>
#include <sys/syscall.h>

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
	int trashfd;
	char metaPath  [PATH_MAX];
	int metafd;
	char homePath  [PATH_MAX];
	size_t homelen;
} SystemPaths;

typedef enum
{
	SUCCESS_EXIT,
	FAILURE,
	SUCCESS_CONTINUE,
	DISABLE,
} FlagResult;


static inline int opendir_nolink(const char *path)
{
	struct open_how how =
	{
		.flags   = O_PATH | O_DIRECTORY | O_CLOEXEC | O_NOFOLLOW,
		.resolve = RESOLVE_NO_SYMLINKS,
	};
	return (int)syscall(SYS_openat2, AT_FDCWD, path, &how, sizeof(how));
}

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
