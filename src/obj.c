#define _GNU_SOURCE
#include <dirent.h>
#include <errno.h>
#include <string.h>
#include <unistd.h>
#include <stdio.h>
#include <sys/stat.h>
#include "include/file.h"
#include "include/path.h"
#include "include/obj.h"
#include "include/gp.h"

int objtype(const char *path)
{
	struct stat st;
	if (lstat(path,&st) == -1) {
		fprintf(stderr,"del: object '%s' stat falied -> %s\n", path, strerror(errno));
		return -1;
	}
	switch (st.st_mode & S_IFMT) {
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
			 return -1;
	 }
}

int rstObj(SystemPaths *syspaths, const char* arg)
{
	char objmdname       [NAME_MAX];
	char objmdfile       [NAME_MAX];
	char objmdPath       [PATH_MAX];
	char objTrashPath    [PATH_MAX];
	char objOriginalPath [PATH_MAX];
	if (mybaseName(objmdname,sizeof(objmdname),arg)) {
		fprintf(stderr,"del: base name for '%s failed\n",arg);
		return 1;
	}
	if (catStrings(objTrashPath,sizeof(objTrashPath),syspaths->trashPath,objmdname) ||
		catStrings(objmdfile,sizeof(objmdfile),objmdname,".trashinfo") ||
		catStrings(objmdPath,sizeof(objmdPath),syspaths->metaPath,objmdfile) ||
		readmdpath(objmdPath,objOriginalPath)) return 1;

	if (renameat2(0,objTrashPath,0,objOriginalPath,RENAME_NOREPLACE)) {
		fprintf(stderr,"del: restoring failed -> %s\n",strerror(errno));
		return 1;
	}
	if (unlink(objmdPath) < 0) {
		fprintf(stderr,"del: unlinking md file failed -> %s\n",strerror(errno));
		return 1;
	}
	printf("Sucessfully restored %s to %s\n",objmdname,objOriginalPath);
	return 0;
}

static int isValidobj(const char *path)
{
	struct stat buff;
	if (lstat(path,&buff) == -1) {
		if (errno == ENOENT || errno == ENOTDIR) return 0;
		return -1;
	}
	return 1;
}

int findTrashCandidate(ObjectAttr *obj,SystemPaths *syspaths)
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

int mvTotrash(ObjectAttr *obj)
{
	if (rename(obj->objectPath,obj->newObjectPath)) {
		fprintf(stderr,"del: failed to move '%s'-> %s\n",obj->objectName,strerror(errno));
		return 1;
	}
	return 0;
}

int rmobj(const char *obj)
{
	int objstat = objtype(obj);
	if ( objstat == -1 ) return 1;
	if (objstat) {
		if (clrdir(obj)) return 1;
		if (rmdir(obj) == -1) {
			fprintf(stderr,"del: failed to remove dir %s -> %s\n" , obj, strerror(errno));
			return 1;
		}
	} else {
		if ( unlink(obj) == -1) {
			fprintf(stderr,"del: unlinking failed -> %s\n",strerror(errno));
			return 1;
		}
	}
	return 0;
}

int clrdir(const char *path)
{
	int status = 0;
	DIR *dir = opendir(path);
    if (!dir) {
		fprintf(stderr,"del: failed to open dir %s -> %s\n" , path , strerror(errno));
		return 1;
	}
    struct dirent *ent;
	while ( (ent = readdir(dir)) != NULL) {
		if(strcmp(ent->d_name,".") == 0 || strcmp(ent->d_name,"..") == 0 ) continue;
		char fullPath[PATH_MAX];
		int pathstat = snprintf(fullPath,sizeof(fullPath),"%s/%s" , path , ent->d_name);
		if (pathstat < 0 || (size_t)pathstat >= sizeof(fullPath)) {
			closedir(dir);
			return 1;
		}
		int typestatus = objtype(fullPath);
		if (typestatus == -1) {
			closedir(dir);
			return 1;
		}
		if (typestatus == 1) {
			if (clrdir(fullPath) != 0) {
				status = 1;
				continue;
			}
			if (rmdir(fullPath) == -1) {
				fprintf(stderr,"del: remove dir failed %s -> %s\n" , fullPath, strerror(errno));
				closedir(dir);
				return 1;
			}

		} else  {
			if (unlink(fullPath) == -1) {
				fprintf(stderr,"del: remove file failed %s -> %s\n" , fullPath, strerror(errno));
				closedir(dir);
				return 1;
			}
		}
	}

	closedir(dir);
	return status;
}

int viewDir(const char *path)
{
    DIR *dir;
    struct dirent *ent;

    dir = opendir(path);
    if (!dir) {
		fprintf(stderr,"del: opening %s: %s\n",path,strerror(errno));
		return 1;
    }
    while ( (ent = readdir(dir)) != NULL) {
		if(strcmp(ent->d_name,".") == 0 || strcmp(ent->d_name,"..") == 0 ) continue;
		printf("%s\n" , ent->d_name);
	}
	closedir(dir);
	return 0;
}
