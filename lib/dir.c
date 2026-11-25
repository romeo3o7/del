#include <errno.h>
#include <dirent.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <stdio.h>
int rmobj(const char *obj);
int clrdir(const char *cd);
int isDir(const char *obj);
int viewDir(const char *cd);

int clrdir(const char *cd) {
	DIR *dir = opendir(cd);
    if (!dir) {
		fprintf(stderr , "failed to open dir %s : %s" , cd , strerror(errno));
		return 1;
	}
    struct dirent *ent;

	while ( (ent = readdir(dir)) != NULL) {
		if(strcmp(ent->d_name,".") == 0 || strcmp(ent->d_name,"..") == 0 ) continue;
		char fullPath[PATH_MAX];
		snprintf(fullPath,sizeof(fullPath),"%s/%s" , cd , ent->d_name);
		if (ent->d_type == DT_DIR) {
			// dir
			clrdir(fullPath);
			if (rmdir(fullPath) == -1)
				fprintf(stderr,"failed to remove dir %s: %s" , fullPath, strerror(errno));

		} else  {
			if (unlink(fullPath) == -1)
				fprintf(stderr,"failed to remove file %s: %s" , fullPath, strerror(errno));
		}
	}

	closedir(dir);
	return 0;
}

int isDir(const char *obj) {
	struct stat sb;
	if (lstat(obj,&sb) == -1) {
		fprintf(stderr,"lstat failed : %s\n",strerror(errno));
		return -1;
	}
	return S_ISDIR(sb.st_mode);
}

int rmobj(const char *obj) {
	struct stat sb;
	if (lstat(obj,&sb) == -1) {
		fprintf(stderr,"lstat failed : %s\n",strerror(errno));
		return 1;
	}

	if (S_ISDIR(sb.st_mode)) {
		clrdir(obj);
		if (rmdir(obj) == -1)
			fprintf(stderr,"failed to remove dir %s: %s" , obj, strerror(errno));
	} else {
		if ( unlink(obj) == -1) {
			fprintf(stderr,"%s: %s\n","restore->unlink",strerror(errno));
			return 1;
		}
	}
	return 0;
}

int viewDir(const char *cd) {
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
