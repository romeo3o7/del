#include <time.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <errno.h>
#include <string.h>
#include <unistd.h>
#include <stdio.h>

#include "include/file.h"
#include "include/gp.h"

static int wrfile(const char *objpath, const char *data)
{
	int fd = open(objpath, O_WRONLY | O_CREAT | O_EXCL , 0600);
	if (fd < 0)
	{
		fprintf(stderr,"del: opening md file '%s' failed: %s\n",objpath, strerror(errno));
		return 1;
	}
	size_t datalen = strlen(data);
	ssize_t bwritten = write(fd, data, datalen);

	if (bwritten < 0 || (size_t)bwritten < datalen )
	{
		fprintf(stderr,"del: write to md file failed. removing file..\n");
		unlink(objpath);
		close(fd);
		return 1;
	}
	close(fd);
	return 0;
}

static int rdfile(const char *objpath,char *databuffer, size_t buffersize)
{

	struct stat sb;
	int fd = open(objpath,O_RDONLY);
	if (fd < 0 || fstat(fd,&sb) == -1)
	{
		fprintf(stderr,"del: opening metadata file '%s' failed: %s\n", objpath, strerror(errno));
		if (fd >= 0) close(fd);
		return 1;
	}

	ssize_t biread = read(fd,databuffer,buffersize);
	if (biread  == -1)
	{
		fprintf(stderr,"del: reading file '%s' failed: %s\n",objpath,strerror(errno));
		close(fd);
		return 1;
	}
	close(fd);

	off_t filesize = sb.st_size;
	if ((size_t)biread >= buffersize || filesize != biread)
	{
		fprintf(stderr,"del: file '%s' is either too large or truncated\n",objpath);
		return 1;
	}
	databuffer[biread] = '\0';
	return 0;
}

int parsemdfile(const char *objmdPath,char *pathbuff, size_t pathbuffsize)
{
	char data[7000];
	if (rdfile(objmdPath,data,sizeof(data))) return 1;

	char header[] = "[Trash Info]\nPath=";
	size_t headsize = sizeof(header) - 1;
	if (strncmp(data,header,headsize) != 0)
	{
		fprintf(stderr,"del: corrupted header in metadata file '%s'\n",objmdPath);
		return 1;
	}
	char *temp = data + headsize;
	char *pathend = strchr(temp,'\n');
	if (pathend == NULL || strncmp(pathend + 1,"DeletionDate=",13) != 0)
	{
		fprintf(stderr,"del: corrupted metadata file '%s'\n",objmdPath);
		return 1;
	}
	ptrdiff_t pathsize = pathend - temp;
	if (pathsize == 0 || (size_t)pathsize + 1 > pathbuffsize)
	{
		fprintf(stderr,"del: path field size is empty or too large '%s'\n",objmdPath);
		return 1;
	}
	memcpy(pathbuff,temp,(size_t)pathsize);
	pathbuff[pathsize] = '\0';
	return 0;
}

int createmdfile(ObjectAttr *obj)
{
	char data[7024];
	if (catStrings(data,sizeof(data),"[Trash Info]\nPath=",obj->objpath))
	{
		return 1;
	}

	size_t datalen = strlen(data);
	data[datalen++] = '\n';

	char deletionTime[32];
    time_t now = time(NULL);
    struct tm *tm = localtime(&now);
    if ( !tm ||
		strftime(deletionTime, sizeof(deletionTime),
		"%Y-%m-%dT%H:%M:%S\n", tm) == 0
	   )
	{
		fprintf(stderr,"del: date retrival failed -> %s\n",strerror(errno));
        return 1;
    }

	if (catStrings(data + datalen , sizeof(data) - datalen, "DeletionDate=", deletionTime)) return 1;
	if (wrfile(obj->objmdpath,data)) return 1;
	return 0;
}
