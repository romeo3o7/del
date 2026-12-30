#include <errno.h>
#include <error.h>
#include <fcntl.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "include/file.h"

int wrfile(int pfd, const char *objname, const char *data)
{
	int fd = openat(pfd, objname, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW, 0600);
	if (fd < 0)
	{
		error(0, errno, "opening metadata file '%s' failed", objname);
		return 1;
	}
	size_t datalen = strlen(data);
	ssize_t bwritten = write(fd, data, datalen);

	if (bwritten < 0 || (size_t)bwritten < datalen)
	{
		error(0, 0, "write to metadata file failed");
		unlinkat(pfd, objname, 0);
		close(fd);
		return 1;
	}
	close(fd);
	return 0;
}

int rdfile(int pfd, const char *objname, char *databuffer, size_t buffersize)
{
	struct stat sb;
	int fd = openat(pfd, objname, O_RDONLY | O_NOFOLLOW);
	if (fd < 0 || fstat(fd, &sb) == -1)
	{
		error(0, errno, "opening metadata file '%s' failed", objname);
		if (fd >= 0)
			close(fd);
		return 1;
	}

	ssize_t biread = read(fd, databuffer, buffersize);
	if (biread == -1)
	{
		error(0, errno, "reading file '%s' failed", objname);
		close(fd);
		return 1;
	}
	close(fd);

	off_t filesize = sb.st_size;
	if ((size_t)biread >= buffersize || filesize != biread)
	{
		error(0, 0, "file '%s' is either too large or truncated", objname);
		return 1;
	}
	databuffer[biread] = '\0';
	return 0;
}
