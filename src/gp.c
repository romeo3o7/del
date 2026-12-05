#include <unistd.h>
#include <errno.h>
#include <dirent.h>
#include <string.h>
#include <sys/stat.h>
#include <ctype.h>
#include <stdio.h>
#include "include/gp.h"

void usage(void)
{
	char msg[] =
		"del [object] (to delete an object)\n"
		"del -- (to disable flags)\ndel [flag]\n"
		"\t-ls\t\tto View Trash content\n"
		"\t-clr\t\tto Clear Trash content\n"
		"\t-fr\t\tto permanently remove an object\n"
		"\t-restore\tto restore an object (the object exact Trash name is needed)\n";
	printf("%s",msg);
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

int conf(const char *prompt)
{
	printf("%s - [y/n]: " , prompt);
	int in = tolower(getc(stdin));
	int c;
	while ((c = getc(stdin)) != '\n' && c != EOF);
	switch (in) {
		case 'y':
			return 0;
		case 'n':
			return 1;
		default:
			return -1;
	}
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

