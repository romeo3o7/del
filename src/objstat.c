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

static int isValidobj(const char *path)
{
	struct stat buff;
	if (lstat(path,&buff) == -1)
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

int objtype(const char *path)
{
	struct stat st;
	if (lstat(path,&st) == -1)
	{
		fprintf(stderr,"del: object '%s' stat falied: %s\n", path, strerror(errno));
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
	char candidate[NAME_MAX];
	strcpy(candidate,obj->objname);
	size_t uniqueValue = 1;
	while(1)
	{
		if (catStrings(obj->objtshpath, sizeof(obj->objtshpath), syspaths->trashPath,candidate)) return 1;
		int bw = snprintf(obj->objmdpath, sizeof(obj->objmdpath), "%s%s.trashinfo" , syspaths->metaPath, candidate);
		if (bw < 0 || (size_t)bw >= sizeof(obj->objmdpath)) return 1;

		int trashstat = isValidobj(obj->objtshpath);
		int metastat  = isValidobj(obj->objmdpath);

		if (trashstat == 0 && metastat == 0)
		{
			break;
		}
		if (trashstat == 1 || metastat == 1)
		{
			char id[32];
			snprintf(id,sizeof(id),".%zu" , uniqueValue++);
			if (catStrings(candidate, sizeof(candidate),obj->objname , id )) return 1;
		}
		else if (trashstat == -1 || metastat == -1)
		{
			fprintf(stderr,"del: %s\n",strerror(errno));
			return 1;
		}
	}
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
