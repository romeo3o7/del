#define _GNU_SOURCE
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <stdio.h>
#include "include/file.h"
#include "include/parser.h"
#include "include/objmorph.h"
#include "include/objstat.h"
#include "include/gp.h"

static int ogtfilepath(const char *objmdPath,char *pathbuff, size_t pathbuffsize)
{
	char data[7000];
	if (rdfile(objmdPath,data,sizeof(data))) return 1;

	char header[] = "[Trash Info]\nPath=";
	size_t headsize = sizeof(header) - 1;
	if (strncmp(data,header,headsize) != 0) {
		fprintf(stderr,"del: corrupted header in metadata file '%s'\n",objmdPath);
		return 1;
	}
	char *temp = data + headsize;
	char *pathend = strchr(temp,'\n');
	if (pathend == NULL || strncmp(pathend + 1,"DeletionDate=",13) != 0) {
		fprintf(stderr,"del: corrupted metadata file '%s'\n",objmdPath);
		return 1;
	}
	ptrdiff_t pathsize = pathend - temp;
	if (pathsize == 0 || (size_t)pathsize + 1 > pathbuffsize) {
		fprintf(stderr,"del: path field size is empty or too large '%s'\n",objmdPath);
		return 1;
	}
	memcpy(pathbuff,temp,(size_t)pathsize);
	pathbuff[pathsize] = '\0';
	return 0;
}

int createmd(ObjectAttr *obj , SystemPaths *syspaths)
{
	char metadataPath[PATH_MAX];
	if (catStrings(metadataPath, sizeof(metadataPath),syspaths->metaPath,obj->trashName) ||
		catStrings(obj->mdfilepath,sizeof(obj->mdfilepath), metadataPath , ".trashinfo")) return 1;

	char data[7024];
	if (catStrings(data,sizeof(data),"[Trash Info]\nPath=",obj->objectPath)) {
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
	if (wrfile(obj->mdfilepath,data)) return 1;
	return 0;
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
		catStrings(objmdPath,sizeof(objmdPath),syspaths->metaPath,objmdfile)) return 1;

	if (ogtfilepath(objmdPath,objOriginalPath,sizeof(objOriginalPath))) return 1;

	if (moveTo(objTrashPath,objOriginalPath)) {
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

int moveTo(char *oldpath, char *newpath)
{
	return renameat2(AT_FDCWD,oldpath,AT_FDCWD,newpath,RENAME_NOREPLACE);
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

