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

#define FAILED_CONTINUE { status = 1; continue; }
#define FAILED_EXIT { status = 1; goto clean; }

struct linux_dirent64 {
    unsigned long long d_ino;
    long               d_off;
    unsigned short     d_reclen;
    unsigned char      d_type;
    char               d_name[];
};

int enttype(int dfd, const char *filename)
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

int opencdir_noLink(int pfd, const char *dirpath)
{
	struct open_how how = {
	    .flags   = O_RDONLY | O_DIRECTORY | O_CLOEXEC | O_NOFOLLOW,
	    .resolve = RESOLVE_NO_SYMLINKS,
	};
	int fd = syscall(SYS_openat2, pfd, dirpath, &how, sizeof(how));
	if (fd < 0)
	{
		fprintf(stderr,"openat2 syscall: %s\n", strerror(errno));
		return -1;
	}
	return fd;
}

int deldir(int pdfd)
{
	int status = 0;
	struct linux_dirent64 *ent = {0};
	char buf[1024];
	ssize_t nread;
	for (;;)
	{
		nread = getdents64(pdfd, buf, sizeof(buf));
		if (nread == -1)
		{
			fprintf(stderr,"getdents: %s\n", strerror(errno));
			return 1;
		}
		if (nread == 0) break;

		for (ssize_t offset = 0; offset < nread; offset += ent->d_reclen)
		{
			ent = (struct linux_dirent64 *)(buf + offset);
			char *name = ent->d_name;
			if (strcmp(name,".") == 0 || strcmp(name,"..") == 0) continue;

			int et = enttype(pdfd, name);
			if (et < 0) FAILED_CONTINUE;
			if (et == 0)
			{
				if (unlinkat(pdfd, name, 0) == -1)
				{
					fprintf(stderr,"unlink: %s\n", strerror(errno));
					FAILED_CONTINUE;
				}
			}
			else
			{
				int cdfd = opencdir_noLink(pdfd, name);
				if (cdfd < 0)
				{
				    status = 1;
				    continue;
				}

				int delstatus = deldir(cdfd);
				close(cdfd);

				if (delstatus) FAILED_CONTINUE;

				if (unlinkat(pdfd, name, AT_REMOVEDIR) == -1)
				{
				    fprintf(stderr, "unlinkat: %s\n", strerror(errno));
					FAILED_CONTINUE;
				}
			}
		}
	}
	return status;
}

int rmobj(const char *obj)
{
	size_t len = strlen(obj);
	if (len >= PATH_MAX)
	{
		fprintf(stderr, "Input too large\n");
		return 1;
	}

	char pdir[PATH_MAX], entry[PATH_MAX];
	strcpy(pdir, obj); strcpy(entry, obj);

	char *dirn = dirname(pdir);
	int fd = opencdir_noLink(AT_FDCWD, dirn);
	if (fd < 0) return 1;

	int status = 0;

	char *base = basename(entry);
	if (strcmp(base, ".")  == 0 ||
		strcmp(base, "..") == 0 ||
		strcmp(base, "/")  == 0) FAILED_EXIT;

	int typestatus = enttype(fd,base);
	if (typestatus < 0) FAILED_EXIT;

	if (typestatus)
	{
		int cfd = opencdir_noLink(fd, base);
		if (cfd < 0) FAILED_EXIT;
		if (deldir(cfd)) FAILED_EXIT;
		close(cfd);
		if (unlinkat(fd, base, AT_REMOVEDIR) == -1)
		{
			fprintf(stderr, "unlinkat: %s\n", strerror(errno));
			status = 1;
		}
	}
	else
	{
		if (unlinkat(fd, base, 0) == -1)
		{
			fprintf(stderr,"unlink: %s\n", strerror(errno));
			status = 1;
		}
	}
clean:
	close(fd);
	return status;
}

