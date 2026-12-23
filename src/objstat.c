#include <errno.h>
#include <string.h>
#include <sys/stat.h>

#include "include/gp.h"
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

int objtype(const char *path)
{
	struct stat st;
	if (lstat(path,&st) == -1)
	{
		fprintf(stderr,"del: object '%s' stat falied: %s\n", path, strerror(errno));
		return -1;
	}
	switch (st.st_mode & S_IFMT)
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
			 fprintf(stderr,"del: type unsupported\n");
			 return -2;
	 }
}

int viewDir(char *path)
{
	char *argument[] = {"ls", "-A" , "--color=auto", path, NULL};
	if (task("/usr/bin/ls",argument) == -1) return 1;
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
