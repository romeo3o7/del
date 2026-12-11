#include <dirent.h>
#include <errno.h>
#include <string.h>
#include <stdio.h>
#include <sys/stat.h>
#include "include/gp.h"
#include "include/objstat.h"

static int isValidobj(const char *path)
{
	struct stat buff;
	if (lstat(path,&buff) == -1) {
		if (errno == ENOENT || errno == ENOTDIR) return 0;
		return -1;
	}
	return 1;
}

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
