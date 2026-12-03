#include <dirent.h>
#include <stdlib.h>
#include <errno.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <stdio.h>
int rmobj(const char *obj);
int clrdir(const char *cd);
int isDir(const char *obj);
int conf(const char *prompt);
int viewDir(const char *cd);
int catStrings(char *dest, size_t destSize, const char *s1, const char *s2);
int gettrash(char *trashPath, char *metaPath, char *homepath);

int gettrash(char *trashPath, char *metaPath, char *homepath)
{
	char dataPath[PATH_MAX];
	char *envhome = getenv("HOME");
	if (!envhome || envhome[0] == '\0' ) {
		fprintf(stderr,"User home directory not defined\n");
		return 1;
	}
	size_t envsize = strlen(envhome);
	if (envsize >= PATH_MAX ) {
		fprintf(stderr,"Home path too large, rejecting\n");
		return 1;
	}
	memcpy(homepath,envhome,envsize);
	if (homepath[envsize-1] != '/') {
		homepath[envsize] = '/';
		homepath[envsize + 1] = '\0';
	} else {
		homepath[envsize] = '\0';
	}
	char *xdgData = getenv("XDG_DATA_HOME");
	if(!xdgData || xdgData[0] == '\0') {
		if (catStrings(dataPath,sizeof(dataPath),homepath,".local/share")) return 1;
	} else {
		size_t xdgSize = strlen(xdgData);
		if (xdgSize >= sizeof(dataPath)) {
			fprintf(stderr,"XDG_DATA Path is too Large\n");
			return 1;
		}
		strcpy(dataPath,xdgData);
	}

	if (catStrings(trashPath,PATH_MAX,dataPath,"/Trash/files/")) return 1;

	if ( access(trashPath , F_OK) < 0 ) {
		fprintf(stderr,"Trash Directory Access: %s\n", strerror(errno));
		return 1;
	}

	if (catStrings(metaPath,PATH_MAX,dataPath,"/Trash/info/")) return 1;

	if ( access(metaPath , F_OK) < 0 ) {
		fprintf(stderr,"Meta Directory Access: %s\n", strerror(errno));
		return 1;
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

int isDir(const char *obj)
{
	struct stat sb;
	if (stat(obj,&sb) == -1) {
		fprintf(stderr,"object stat: %s\n",strerror(errno));
		return -1;
	}
	return S_ISDIR(sb.st_mode);
}

int rmobj(const char *obj)
{
	int objstat = isDir(obj);
	if ( objstat == -1 ) return 1;

	int confstatus = conf("Are You Sure? It Will be Removed Permanently");
	if (confstatus != 0) return confstatus;

	else if (objstat) {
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
