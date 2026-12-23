#define _GNU_SOURCE
#include <fcntl.h>
#include <linux/openat2.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <stdio.h>
#include <linux/limits.h>
#include <libgen.h>
#include <string.h>

typedef struct
{
	int pfd;
	char pPath[PATH_MAX];
	char objname[NAME_MAX];
} objattr;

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

	char buff[32];
	snprintf(buff, sizeof(buff) , "/proc/self/fd/%d", obj.pfd);

	ssize_t br = readlink(buff, obj.pPath, sizeof(obj.pPath));

	if (br == -1)
	{
	    perror("readlink");
	    return 1;
	}

	if ((size_t)br == sizeof(obj.pPath))
	{
	    fprintf(stderr, "Parent pathname too long\n");
	    return 1;
	}
	obj.pPath[br] = '\0';

	close(obj.pfd);

	char basebuff[PATH_MAX];
	strcpy(basebuff,path);
	char *base = basename(basebuff);
	if (strlen(base) > NAME_MAX)
	{
	    fprintf(stderr, "Filename too long\n");
	    return 1;
	}
	strcpy(obj.objname, base);

	return 0;
}
