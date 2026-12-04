#define _GNU_SOURCE
#include <errno.h>
#include <dirent.h>
#include <string.h>
#include <unistd.h>
#include <stdio.h>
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

//int moveTOtrash(char *candidateName,char*objectName,char*trashPath,char*newObjectPath,char*objectPath)
//{
//	strcpy(candidateName,objectName);
//	size_t uniqueValue = 1;
//	while(1) {
//		if (catStrings(newObjectPath, sizeof(newObjectPath), trashPath,candidateName)) return 1;
//		if (renameat2(0,objectPath,0,newObjectPath,RENAME_NOREPLACE) == 0) break;
//		if (errno == EEXIST) {
//			char id[32];
//			snprintf(id,sizeof(id),".%zu" , uniqueValue++);
//			if (catStrings(candidateName, sizeof(candidateName),objectName , id )) return 1;
//			continue;
//		}
//		fprintf(stderr,"del: failed to move''%s': %s\n",objectName,strerror(errno));
//		return 1;
//	}
//	return 0;
//}

int viewDir(const char *cd)
{
    DIR *dir;
    struct dirent *ent;

    dir = opendir(cd);
    if (!dir) {
        perror("opendir");
		return 1;
    }
    while ( (ent = readdir(dir)) != NULL) {
		if(strcmp(ent->d_name,".") == 0 || strcmp(ent->d_name,"..") == 0 ) continue;
		printf("%s\n" , ent->d_name);
	}
	closedir(dir);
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

int clrdir(const char *cd)
{
	DIR *dir = opendir(cd);
    if (!dir) {
		fprintf(stderr , "failed to open dir %s : %s\n" , cd , strerror(errno));
		return 1;
	}
    struct dirent *ent;
	while ( (ent = readdir(dir)) != NULL) {
		if(strcmp(ent->d_name,".") == 0 || strcmp(ent->d_name,"..") == 0 ) continue;
		char fullPath[PATH_MAX];
		snprintf(fullPath,sizeof(fullPath),"%s/%s" , cd , ent->d_name);
		if (ent->d_type == DT_DIR) {
			clrdir(fullPath);
			if (rmdir(fullPath) == -1) {
				fprintf(stderr,"failed to remove dir %s: %s\n" , fullPath, strerror(errno));
				return 1;
			}

		} else  {
			if (unlink(fullPath) == -1) {
				fprintf(stderr,"failed to remove file %s: %s\n" , fullPath, strerror(errno));
				return 1;
			}
		}
	}

	closedir(dir);
	return 0;
}
