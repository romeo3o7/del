#define _GNU_SOURCE
#include <errno.h>
#include <string.h>
#include <unistd.h>
#include <stdio.h>
#include <sys/stat.h>
#include "include/str.h"
#include "include/file.h"
#include "include/obj.h"
#include "include/gp.h"

int rstObj(SystemPaths *syspaths, const char* arg)
{
	char objmdfile       [NAME_MAX];
	char objmdPath       [PATH_MAX];
	char objTrashPath    [PATH_MAX];
	char objOriginalPath [PATH_MAX];
	if (catStrings(objTrashPath,sizeof(objTrashPath),syspaths->trashPath,arg)) return 1;
	if (catStrings(objmdfile,sizeof(objmdfile),arg,".trashinfo")) return 1;
	if (catStrings(objmdPath,sizeof(objmdPath),syspaths->metaPath,objmdfile)) return 1;
	if (readmdpath(objmdPath,objOriginalPath)) return 1;
	if (renameat2(0,objTrashPath,0,objOriginalPath,RENAME_NOREPLACE)) {
		fprintf(stderr,"restore->move: %s\n",strerror(errno));
		return 1;
	}
	if (unlink(objmdPath) < 0) {
		fprintf(stderr,"restore->unlink: %s\n",strerror(errno));
		return 1;
	}
	printf("Sucessfully restored %s to %s\n",arg,objOriginalPath);
	return 0;
}

static int isValidobj(const char *path)
{
	struct stat buff;
	if (lstat(path,&buff) == -1) {
		if (errno == ENOENT || errno == ENOTDIR) {
			return 0;
		} else {
			return -1;
		}
	}
	return 1;
}

int findCandidate(ObjectAttr *obj,SystemPaths *syspaths)
{
	strcpy(obj->trashName,obj->objectName);
	size_t uniqueValue = 1;
	while(1) {
		if (catStrings(obj->newObjectPath, sizeof(obj->newObjectPath), syspaths->trashPath,obj->trashName)) return 1;
		int trashstat = isValidobj(obj->newObjectPath);
		if (trashstat == 0) break;
		if (trashstat == 1) {
			char id[32];
			snprintf(id,sizeof(id),".%zu" , uniqueValue++);
			if (catStrings(obj->trashName, sizeof(obj->trashName),obj->objectName , id )) return 1;
		}
		else if (trashstat == -1) {
			fprintf(stderr,"del: %s\n",strerror(errno));
			return 1;
		}
	}
	return 0;
}

int moveTOtrash(ObjectAttr *obj)
{
	if (renameat2(0,obj->objectPath,0,obj->newObjectPath,RENAME_NOREPLACE)) {
		fprintf(stderr,"del: failed to move '%s': %s\n",obj->objectName,strerror(errno));
		return 1;
	}
	return 0;
}

int rmobj(const char *obj)
{
	int objstat = isDir(obj);
	if ( objstat == -1 ) return 1;

	int confstatus = conf("Are You Sure? It Will be Removed Permanently");
	if (confstatus != 0) return confstatus;

	if (objstat) {
		if (clrdir(obj)) return 1;
		if (rmdir(obj) == -1) {
			fprintf(stderr,"failed to remove dir %s: %s\n" , obj, strerror(errno));
			return 1;
		}
	} else {
		if ( unlink(obj) == -1) {
			fprintf(stderr,"%s: %s\n","restore->unlink\n",strerror(errno));
			return 1;
		}
	}
	return 0;
}

