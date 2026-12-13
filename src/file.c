#include <fcntl.h>
#include <errno.h>
#include <string.h>
#include <unistd.h>
#include <stdio.h>
#include "include/file.h"

int wrfile(const char *objpath, const char *data)
{
	int fd = open(objpath, O_WRONLY | O_CREAT | O_EXCL , 0600);
	if (fd < 0) {
		fprintf(stderr,"del: opening md file '%s' failed -> %s\n",objpath, strerror(errno));
		return 1;
	}
	size_t datalen = strlen(data);
	ssize_t bwritten = write(fd, data, datalen);

	if (bwritten < 0 || (size_t)bwritten < datalen ) {
		fprintf(stderr,"del: write to md file failed removing stale file\n");
		unlink(objpath);
		close(fd);
		return 1;
	}
	close(fd);
	return 0;
}

int readmdpath(const char *objmdPath,char *dest)
{
	int fd = open(objmdPath,O_RDONLY);
	if (fd < 0) {
		fprintf(stderr,"del: opening md file failed -> %s\n",strerror(errno));
		return 1;
	}
	size_t header = sizeof("[Trash Info]\nPath=");
	char buffer[PATH_MAX];
	lseek(fd,(long)header-1,SEEK_SET);
	ssize_t biread = read(fd,buffer,sizeof(buffer)-1);
	if ( biread  == -1 ) {
		fprintf(stderr,"del->read %s: %s\n",objmdPath,strerror(errno));
		close(fd);
		return 1;
	}
	buffer[biread] = '\0';
	size_t o = 0;
	for(;(buffer[o] != '\n') && (buffer[o] != '\0') ;o++) {
		dest[o] = buffer[o];
	}
	dest[o] = '\0';

	close(fd);
	return 0;
}
