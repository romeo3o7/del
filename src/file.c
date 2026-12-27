#include <fcntl.h>
#include <sys/stat.h>
#include <errno.h>
#include <string.h>
#include <unistd.h>
#include <stdio.h>

#include "include/file.h"
#include "include/structure.h"

int wrfile(ObjectAttr *obj, SystemPaths *syspaths ,const char *data)
{
	int fd = openat(syspaths->metafd,obj->objmdname, O_WRONLY | O_CREAT | O_EXCL , 0600);
	if (fd < 0)
	{
		fprintf(stderr,"del: opening md file '%s' failed: %s\n",obj->objmdname, strerror(errno));
		return 1;
	}
	size_t datalen = strlen(data);
	ssize_t bwritten = write(fd, data, datalen);

	if (bwritten < 0 || (size_t)bwritten < datalen )
	{
		fprintf(stderr,"del: write to md file failed. removing file..\n");
		unlinkat(syspaths->metafd, obj->objmdname, 0);
		close(fd);
		return 1;
	}
	close(fd);
	return 0;
}

int rdfile(int pfd, const char *objname,char *databuffer, size_t buffersize)
{
	struct stat sb;
	int fd = openat(pfd,objname,O_RDONLY);
	if (fd < 0 || fstat(fd,&sb) == -1)
	{
		fprintf(stderr,"del: opening metadata file '%s' failed: %s\n", objname, strerror(errno));
		if (fd >= 0) close(fd);
		return 1;
	}

	ssize_t biread = read(fd,databuffer,buffersize);
	if (biread  == -1)
	{
		fprintf(stderr,"del: reading file '%s' failed: %s\n",objname,strerror(errno));
		close(fd);
		return 1;
	}
	close(fd);

	off_t filesize = sb.st_size;
	if ((size_t)biread >= buffersize || filesize != biread)
	{
		fprintf(stderr,"del: file '%s' is either too large or truncated\n",objname);
		return 1;
	}
	databuffer[biread] = '\0';
	return 0;
}


