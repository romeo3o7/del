#define _GNU_SOURCE
#include <fcntl.h>
#include <linux/openat2.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <stdio.h>
#include <linux/limits.h>
#include <libgen.h>
#include <string.h>
#include <sys/stat.h>
#include <errno.h>

#include "include/structure.h"
#include "include/path.h"

static int getfdpath(int fd, char *dest, size_t destsize)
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

static int getobjtype(ObjectAttr *obj)
{
	struct stat sb;
	if (fstatat(obj->pfd, obj->objname, &sb, AT_SYMLINK_NOFOLLOW) == -1)
	{
		fprintf(stderr,"del: object '%s' stat: %s\n", obj->objname,strerror(errno));
		return 1;
	}
	switch (sb.st_mode & S_IFMT)
	{
	 case S_IFDIR:
		 obj->objtype = 1;
		 break;
	 case S_IFBLK:
	 case S_IFCHR:
	 case S_IFIFO:
	 case S_IFLNK:
	 case S_IFREG:
	 case S_IFSOCK:
		 obj->objtype = 0;
		 break;
	 default:
		fprintf(stderr,"del: fstatat: object '%s' type unknown \n", obj->objname);
	 }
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

	struct open_how how =
	{
	    .flags   = O_PATH | O_DIRECTORY | O_CLOEXEC | O_NOFOLLOW,
	    .resolve = RESOLVE_NO_SYMLINKS,
	};
	obj->pfd = (int)syscall(SYS_openat2, AT_FDCWD, dir, &how, sizeof(how));
	if (obj->pfd < 0)
	{
		fprintf(stderr,"deL: processing path: openat2: %s\n" , strerror(errno));
		return 1;
	}

	if (getobjtype(obj))
	{
		close(obj->pfd);
		return 1;
	}
	char parent[PATH_MAX];
	if (getfdpath(obj->pfd, parent, sizeof(parent)))
	{
		close(obj->pfd);
		return 1;
	}
	int ishomeparent = strncmp(syspaths->homePath, parent, syspaths->homelen) == 0;

	if (!ishomeparent)
	{
	    fprintf(stderr, "del: operation not allowed\n");
		return 1;
	}

	int snpstatus = snprintf(obj->objpath,sizeof(obj->objpath), "%s/%s", parent, obj->objname);
	if (snpstatus < 0 || (size_t)snpstatus >= sizeof(obj->objpath)) return 1;

	return 0;
}
