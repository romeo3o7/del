#include <fcntl.h>
#include <errno.h>
#include <dirent.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <stdio.h>
#include "include/gp.h"
#include "include/file.h"

int createObjMDfile(ObjectAttr *obj , SystemPaths *syspaths)
{
	char metadataPath[PATH_MAX];
	if (catStrings(metadataPath, sizeof(metadataPath),syspaths->metaPath,obj->trashName)) return 1;

	if (catStrings(obj->mdfilepath,sizeof(obj->mdfilepath), metadataPath , ".trashinfo")) return 1;

	int fd = open(obj->mdfilepath, O_WRONLY | O_CREAT,0600);
	if (fd < 0) {
		fprintf(stderr,"del: opening md file '%s' failed -> %s\n",obj->trashName, strerror(errno));
		return 1;
	}

	char *x = "[Trash Info]\nPath=";

	char data[PATH_MAX + NAME_MAX + 32];
	if (catStrings(data,sizeof(data),x,obj->objectPath)) {
		close(fd);
		return 1;
	}

	size_t dlen = strlen(data);
	data[dlen++] = '\n';
	data[dlen] = '\0';

	char deletionTime[32];
    time_t now = time(NULL);
    struct tm *tm = localtime(&now);

    if (!tm || strftime(deletionTime, sizeof(deletionTime),"%Y-%m-%dT%H:%M:%S\n", tm) == 0) {
		fprintf(stderr,"del: date -> %s\n",strerror(errno));
        close(fd);
        return 1;
    }

	char *y = "DeletionDate=";

	if (catStrings(data + dlen ,sizeof(data) - dlen ,y,deletionTime)) {
		close(fd);
		return 1;
	}

	if (write(fd, data , strlen(data)) < 0 ) {
		fprintf(stderr,"del: write to md file '%s' failed -> %s\n", obj->trashName,strerror(errno));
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
