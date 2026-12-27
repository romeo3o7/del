#ifndef STRUCTURE_H
#define STRUCTURE_H

#include <linux/limits.h>
#include <stdio.h>
#include <string.h>

#include <stddef.h>
#include <fcntl.h>
#include <unistd.h>
#include <linux/openat2.h>
#include <sys/syscall.h>

#define DEL_MDNAME_MAX  (NAME_MAX + 1) // name.999.trashinfo
#define DEL_TSHNAME_MAX (DEL_MDNAME_MAX - (sizeof(".trashinfo") - 1)) // name.999
#define DEL_OBJNAME_MAX (DEL_MDNAME_MAX - (sizeof(".999.trashinfo") - 1)) // name

typedef struct
{
	int pfd;
	int objtype;
	char objname    [DEL_OBJNAME_MAX];
	char objpath    [PATH_MAX];
	char objtshname [DEL_TSHNAME_MAX];
	char objmdname  [DEL_MDNAME_MAX];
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


static inline int opendir_nolink(int pfd, int read, const char *path)
{
	struct open_how how =
	{
		.flags   = ( read ? O_RDONLY : O_PATH )| O_DIRECTORY | O_CLOEXEC | O_NOFOLLOW,
		.resolve = RESOLVE_NO_SYMLINKS | (pfd == AT_FDCWD ? 0 : RESOLVE_BENEATH)
	};
	return (int)syscall(SYS_openat2, pfd, path, &how, sizeof(how));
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

#define ABORT_CLEAN(fd)	 \
do { 					 \
	close(fd);	 		 \
	return 1;			 \
}while(0);

#endif
