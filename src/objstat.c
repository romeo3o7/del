#include <time.h>
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <stdio.h>
#include <sys/stat.h>

#include "include/gp.h"
#include "include/file.h"
#include "include/objstat.h"
#include "include/proc.h"

static int isValidfdobj(int pdfd, char *name)
{
	struct stat st;
	if (fstatat(pdfd, name, &st, AT_SYMLINK_NOFOLLOW ) == -1)
	{
		if (errno == ENOENT || errno == ENOTDIR) return 0;
		return -1;
	}
	return 1;
}

int objfdtype(int pdfd, char *name)
{
	struct stat st;
	if (fstatat(pdfd, name, &st, AT_SYMLINK_NOFOLLOW) == -1)
	{
		fprintf(stderr,"del: object '%s' stat: %s\n", name,strerror(errno));
		return -1;
	}
	return S_ISDIR(st.st_mode);
}

int viewDir(char *path)
{
	char *argument[] = {"ls", "-A" , "--color=auto", path, NULL};
	if (task("/usr/bin/ls",argument)) return 1;
	return 0;
}

int findTrashCandidate(ObjectAttr *obj,SystemPaths *syspaths)
{
	strcpy(obj->objtshname,obj->objname);
	size_t uniqueValue = 1;
	while(1)
	{
		if (catStrings(obj->objmdname, sizeof(obj->objmdname), obj->objtshname, ".trashinfo")) return 1;

		int trashstat = isValidfdobj(syspaths->trashfd,obj->objtshname);
		int metastat = isValidfdobj(syspaths->metafd, obj->objmdname);

		if (trashstat == 0 && metastat == 0)
		{
			break;
		}
		if (trashstat == 1 || metastat == 1)
		{
			if (uniqueValue > 999)
			{
				fprintf(stderr,"del: file not removed: too many trashed copies of '%s'\n", obj->objname);
				return 1;
			}
			char id[32];
			snprintf(id,sizeof(id),".%zu" , uniqueValue++);
			if (catStrings(obj->objtshname, sizeof(obj->objtshname),obj->objname , id )) return 1;
		}
		else if (trashstat == -1 || metastat == -1)
		{
			fprintf(stderr,"del: %s\n",strerror(errno));
			return 1;
		}
	}
	return 0;
}

int createmdfile(ObjectAttr *obj, SystemPaths *syspaths)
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
	if (wrfile(syspaths->metafd,obj->objmdname,data)) return 1;
	return 0;
}
