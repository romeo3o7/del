#include <fcntl.h>
#include <linux/openat2.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <dirent.h>

#include "include/rmdir.h"
#include "include/objstat.h"
#include "include/structure.h"

struct linux_dirent64 {
    unsigned long long d_ino;
    long               d_off;
    unsigned short     d_reclen;
    unsigned char      d_type;
    char               d_name[];
};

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

			int objstat = objfdtype(pdfd, name);
			if (objstat == -1) ABORT_ITERATION(status,1)
			if (objstat == 1)
			{
				int cdfd = opendir_nolink(pdfd,1,name);
				if (cdfd < 0) ABORT_ITERATION(status,1)

				int delstatus = deldir(cdfd);
				close(cdfd);

				if (delstatus) ABORT_ITERATION(status,1)

				if (unlinkat(pdfd, name, AT_REMOVEDIR) == -1)
				{
				    fprintf(stderr, "del: removing entry failed: %s\n", strerror(errno));
					ABORT_ITERATION(status,1)
				}
			}
			else
			{
				if (unlinkat(pdfd, name, 0) == -1)
				{
					fprintf(stderr,"del: removing entry failed: %s\n", strerror(errno));
					ABORT_ITERATION(status,1)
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
		int cfd = opendir_nolink(obj->pfd,1,obj->objname);
		if (cfd < 0) return 1;

		int delstatus = deldir(cfd);
		close(cfd);
		if (delstatus) return 1;

		if (unlinkat(obj->pfd, obj->objname, AT_REMOVEDIR) == -1)
		{
			fprintf(stderr, "del: removing entry failed: %s\n", strerror(errno));
			status = 1;
		}
	}
	else
	{
		if (unlinkat(obj->pfd, obj->objname, 0) == -1)
		{
			fprintf(stderr, "del: removing entry failed: %s\n", strerror(errno));
			status = 1;
		}
	}
	return status;
}

