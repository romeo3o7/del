#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <unistd.h>
#include <stdio.h>

#include "include/file.h"
#include "include/restore.h"
#include "include/path.h"
#include "include/gp.h"

static int parsemdfile(int fd, const char *objmdname,char *pathbuff, size_t pathbuffsize)
{
	char data[7000];
	if (rdfile(fd, objmdname,data,sizeof(data))) return 1;

	char header[] = "[Trash Info]\nPath=";
	size_t headsize = sizeof(header) - 1;
	if (strncmp(data,header,headsize) != 0)
	{
		fprintf(stderr,"del: corrupted header in metadata file '%s'\n",objmdname);
		return 1;
	}
	char *temp = data + headsize;
	char *pathend = strchr(temp,'\n');
	if (pathend == NULL || strncmp(pathend + 1,"DeletionDate=",13) != 0)
	{
		fprintf(stderr,"del: corrupted metadata file '%s'\n",objmdname);
		return 1;
	}
	ptrdiff_t pathsize = pathend - temp;
	if (pathsize == 0 || (size_t)pathsize + 1 > pathbuffsize)
	{
		fprintf(stderr,"del: path field size is empty or too large '%s'\n",objmdname);
		return 1;
	}
	memcpy(pathbuff,temp,(size_t)pathsize);
	pathbuff[pathsize] = '\0';
	return 0;
}

int rstObj(SystemPaths *syspaths, ObjectAttr *obj, const char* arg)
{
	char objoldpath [PATH_MAX];

	if (strlen(arg) >= sizeof(obj->objname)) return 1;

	if (mybasename(arg, obj->objname,sizeof(obj->objname)) ||
		catStrings(obj->objmdname, sizeof(obj->objmdname), obj->objname, ".trashinfo") )
	{
		fprintf(stderr,"del: base name for '%s failed\n",arg);
		return 1;
	}

	if (parsemdfile(syspaths->metafd, obj->objmdname, objoldpath,sizeof(objoldpath))) return 1;

	if (renameat2(syspaths->trashfd, obj->objname,AT_FDCWD,objoldpath,RENAME_NOREPLACE))
	{
		fprintf(stderr,"del: restoring failed: %s\n",strerror(errno));
		return 1;
	}
	if (unlinkat(syspaths->metafd,obj->objmdname,0) < 0)
	{
		fprintf(stderr,"del: removing md file failed: %s\n",strerror(errno));
		return 1;
	}
	printf("Sucessfully restored '%s' to '%s'\n", obj->objname, objoldpath);
	return 0;
}

