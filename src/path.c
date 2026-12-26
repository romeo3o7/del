#include <unistd.h>
#include <stdio.h>
#include <linux/limits.h>
#include <libgen.h>
#include <string.h>
#include <errno.h>

#include "include/objstat.h"
#include "include/structure.h"
#include "include/path.h"

int getfdpath(int fd, char *dest, size_t destsize)
{
	char buff[32];
	snprintf(buff, sizeof(buff) , "/proc/self/fd/%d", fd);

	ssize_t br = readlink(buff, dest, destsize);

	if (br == -1)
	{
	    fprintf(stderr, "del: obtaining path from fd: %s\n", strerror(errno));
	    return 1;
	}

	if ((size_t)br == destsize)
	{
	    fprintf(stderr, "del: obtaining path from fd: Parent pathname too long\n");
	    return 1;
	}
	dest[br] = '\0';
	return 0;
}

int mybasename(const char *path, char *dest, size_t destsize)
{
	char basebuff[PATH_MAX];
	strcpy(basebuff,path);

	char *base = basename(basebuff);
	if (strlen(base) >= destsize)
	{
	    fprintf(stderr, "del: basename path: Filename too long\n");
	    return 1;
	}
	strcpy(dest, base);

	if (strcmp(dest, ".")  == 0 ||
		strcmp(dest, "..") == 0 ||
		strcmp(dest, "/")  == 0)
	{
		fprintf(stderr,"deL: paths such as '.' or '..' or '/' are rejected\n");
		return 1;
	}
	return 0;
}

int processPath(const char *path, ObjectAttr *obj, const SystemPaths *syspaths)
{
	obj->pfd = -1;
	if (path[0] == '\0' || strlen(path) >= PATH_MAX) return 1;

	if (mybasename(path, obj->objname,sizeof(obj->objname))) return 1;

	char dirbuff[PATH_MAX];

	strcpy(dirbuff,path);
	char *dir = dirname(dirbuff);

	if (dir == NULL) return 1;

	obj->pfd = opendir_nolink(AT_FDCWD, 0, dir);

	if (obj->pfd < 0)
	{
		fprintf(stderr,"deL: processing path: %s\n" , strerror(errno));
		return 1;
	}
	int objtype = objfdtype(obj->pfd, obj->objname);
	if (objtype == 1) obj->objtype = 1;
	else if (objtype == 0) obj->objtype = 0;
	else ABORT_CLEAN(obj->pfd)

	char parent[PATH_MAX];
	if (getfdpath(obj->pfd, parent, sizeof(parent))) ABORT_CLEAN(obj->pfd)

	int ishomeparent =
		(strncmp(syspaths->homePath, parent, syspaths->homelen) == 0 &&
				(parent[syspaths->homelen] == '\0' ||
				 parent[syspaths->homelen] == '/' )
		 );

	if (!ishomeparent)
	{
	    fprintf(stderr, "del: operation not allowed\n");
		ABORT_CLEAN(obj->pfd)
	}

	int snpstatus = snprintf(obj->objpath,sizeof(obj->objpath), "%s/%s", parent, obj->objname);
	if (snpstatus < 0 || (size_t)snpstatus >= sizeof(obj->objpath)) ABORT_CLEAN(obj->pfd)

	return 0;
}
