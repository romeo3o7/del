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

typedef struct
{
	int pfd;
	int objtype;
	char objname[NAME_MAX];
} objattr;

int getfdpath(int fd, char *dest, size_t destsize)
{
	char buff[32];
	snprintf(buff, sizeof(buff) , "/proc/self/fd/%d", fd);

	ssize_t br = readlink(buff, dest, destsize);

	if (br == -1)
	{
	    perror("readlink");
	    return 1;
	}

	if ((size_t)br == destsize)
	{
	    fprintf(stderr, "Parent pathname too long\n");
	    return 1;
	}
	dest[br] = '\0';
	return 0;
}

int getobjtype(objattr *obj)
{
	struct stat sb;
	if (fstatat(obj->pfd, obj->objname, &sb, AT_SYMLINK_NOFOLLOW) == -1)
	{
		fprintf(stderr,"fstatat: %s\n", strerror(errno));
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
		 return 1;
	 }
	return 0;
}

int processPath(const char *path)
{
	if (path[1] == '\0' || strlen(path) >= PATH_MAX) return 1;

	char dirbuff[PATH_MAX];

	strcpy(dirbuff,path);
	char *dir = dirname(dirbuff);

	if (dir == NULL) return 1;

	objattr obj = {0};
	struct open_how how =
	{
	    .flags   = O_PATH | O_DIRECTORY | O_CLOEXEC | O_NOFOLLOW,
	    .resolve = RESOLVE_NO_SYMLINKS,
	};
	obj.pfd = syscall(SYS_openat2, AT_FDCWD, dir, &how, sizeof(how));
	if (obj.pfd < 0)
	{
		perror("open");
		return 1;
	}

	char basebuff[PATH_MAX];
	strcpy(basebuff,path);
	char *base = basename(basebuff);
	if (strlen(base) > NAME_MAX)
	{
	    fprintf(stderr, "Filename too long\n");
	    return 1;
	}
	strcpy(obj.objname, base);
	if (getobjtype(&obj)) return 1;

	return 0;
}
