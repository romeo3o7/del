#define _GNU_SOURCE
#include <fcntl.h>
#include <libgen.h>
#include <linux/openat2.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <sys/stat.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <dirent.h>

#include "include/rmdir.h"

#define FAILED_CONTINUE { status = 1; continue; }

struct linux_dirent64 {
    unsigned long long d_ino;
    long               d_off;
    unsigned short     d_reclen;
    unsigned char      d_type;
    char               d_name[];
};

static int enttype(int dfd, const char *filename)
{
	struct stat sb;
	if (fstatat(dfd, filename, &sb, AT_SYMLINK_NOFOLLOW) == -1)
	{
		fprintf(stderr,"fstatat: %s\n", strerror(errno));
		return -1;
	}
	switch (sb.st_mode & S_IFMT)
	{
	 case S_IFDIR:
		 return 1;
	 case S_IFBLK:
	 case S_IFCHR:
	 case S_IFIFO:
	 case S_IFLNK:
	 case S_IFREG:
	 case S_IFSOCK:
		 return 0;
	 default:
		 return -2;
	 }
}

static int opencdir_noLink(int pfd, const char *dirpath)
{
	struct open_how how = {
	    .flags   = O_RDONLY | O_DIRECTORY | O_CLOEXEC | O_NOFOLLOW,
	    .resolve = RESOLVE_NO_SYMLINKS,
	};
	int fd = (int)syscall(SYS_openat2, pfd, dirpath, &how, sizeof(how));
	if (fd < 0)
	{
		fprintf(stderr,"del: opening directory '%s' failed: %s\n", dirpath, strerror(errno));
		return -1;
	}
	return fd;
}

int deldir(int pdfd)
{
	int status = 0;
	struct linux_dirent64 *ent = {0};
	_Alignas(struct linux_dirent64) char buf[1024];
	ssize_t nread;
	for (;;)
	{
		nread = getdents64(pdfd, buf, sizeof(buf));
		if (nread == -1)
		{
			fprintf(stderr,"del: obtaining entries failed: %s\n", strerror(errno));
			return 1;
		}
		if (nread == 0) break;

		for (ssize_t offset = 0; offset < nread; offset += ent->d_reclen)
		{
			ent = (struct linux_dirent64 *)(void *)(buf + offset);
			char *name = ent->d_name;
			if (strcmp(name,".") == 0 || strcmp(name,"..") == 0) continue;

			int et = enttype(pdfd, name);
			if (et < 0) FAILED_CONTINUE
			if (et == 0)
			{
				if (unlinkat(pdfd, name, 0) == -1)
				{
					fprintf(stderr,"unlink: %s\n", strerror(errno));
					FAILED_CONTINUE
				}
			}
			else
			{
				int cdfd = opencdir_noLink(pdfd, name);
				if (cdfd < 0) FAILED_CONTINUE

				int delstatus = deldir(cdfd);
				close(cdfd);

				if (delstatus) FAILED_CONTINUE

				if (unlinkat(pdfd, name, AT_REMOVEDIR) == -1)
				{
				    fprintf(stderr, "del removing entry failed: %s\n", strerror(errno));
					FAILED_CONTINUE
				}
			}
		}
	}
	return status;
}

int rmobj(ObjectAttr *obj)
{
	int status = 0;

	if (obj->objtype)
	{
		int cfd = opencdir_noLink(obj->pfd, obj->objname);
		if (cfd < 0) return 1;

		int delstatus = deldir(cfd);
		close(cfd);
		if (delstatus) return 1;

		if (unlinkat(obj->pfd, obj->objname, AT_REMOVEDIR) == -1)
		{
			fprintf(stderr, "del removing entry failed: %s\n", strerror(errno));
			status = 1;
		}
	}
	else
	{
		if (unlinkat(obj->pfd, obj->objname, 0) == -1)
		{
			fprintf(stderr, "del removing entry failed: %s\n", strerror(errno));
			status = 1;
		}
	}
	return status;
}

