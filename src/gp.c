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
	if (lstat(obj,&sb) == -1) {
		fprintf(stderr,"del: object info retrival failed '%s' -> %s\n",obj,strerror(errno));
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

int clrdir(const char *path)
{
	DIR *dir = opendir(path);
    if (!dir) {
		fprintf(stderr,"del: failed to open dir %s -> %s\n" , path , strerror(errno));
		return 1;
	}
    struct dirent *ent;
	while ( (ent = readdir(dir)) != NULL) {
		if(strcmp(ent->d_name,".") == 0 || strcmp(ent->d_name,"..") == 0 ) continue;
		char fullPath[PATH_MAX];
		snprintf(fullPath,sizeof(fullPath),"%s/%s" , path , ent->d_name);
		if (ent->d_type == DT_DIR) {
			clrdir(fullPath);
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
	return 0;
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

int catStrings(char *dest, size_t destSize, const char *s1, const char *s2)
{
	if(destSize == 0) return 1;
	size_t s1Size = strlen(s1);
	size_t s2Size = strlen(s2);
	if (s1Size + s2Size + 1 > destSize ) {
		fprintf(stderr,"del: concating strings, argument too large\n");
		return 1;
	}
	memcpy(dest,s1,s1Size);
	memcpy(dest + s1Size ,s2,s2Size);
	dest[s1Size + s2Size] = '\0';
	return 0;
}
