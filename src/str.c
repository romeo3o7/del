#include <string.h>
#include <errno.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdio.h>
#include <linux/limits.h>
#include "include/str.h"

int catStrings(char *dest, size_t destSize, const char *s1, const char *s2)
{
	if(destSize == 0) return 1;
	size_t s1Size = strlen(s1);
	size_t s2Size = strlen(s2);
	if (s1Size + s2Size + 1 > destSize ) {
		fprintf(stderr,"concating strings :argument too large\n");
		return 1;
	}
	memcpy(dest,s1,s1Size);
	memcpy(dest + s1Size ,s2,s2Size);
	dest[s1Size + s2Size] = '\0';
	return 0;
}

int baseName(char *dest, size_t destSize, char *arg)
{
    size_t len = strlen(arg);
    if (len == 0) return 1;
    size_t right = len - 1;
	// start from the end, if '/' trim
    while (right > 0 && arg[right] == '/') right--;
	if (arg[right] == '/' && right == 0) return 1;

    size_t left = right;
	// start where right stopped, trim out '/' prefix
    while (left > 0 && arg[left - 1] != '/') left--;
	// how much to copy
    size_t delta = right - left + 1;
	if (delta >= destSize) return 1;
    memcpy(dest, arg + left, delta);
    dest[delta] = '\0';
    return 0;
}

int nothome(const char *home, const char *path)
{
	size_t homelen = strlen(home);
	if (strncmp(home,path,homelen) != 0) return 1;
	return 0;
}

int getsyspaths(SystemPaths *syspaths)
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
	memcpy(syspaths->homePath,envhome,envsize);
	if (syspaths->homePath[envsize-1] != '/') {
		syspaths->homePath[envsize] = '/';
		syspaths->homePath[envsize + 1] = '\0';
	} else {
		syspaths->homePath[envsize] = '\0';
	}
	char *xdgData = getenv("XDG_DATA_HOME");
	if(!xdgData || xdgData[0] == '\0') {
		if (catStrings(dataPath,sizeof(dataPath),syspaths->homePath,".local/share")) return 1;
	} else {
		size_t xdgSize = strlen(xdgData);
		if (xdgSize >= sizeof(dataPath)) {
			fprintf(stderr,"XDG_DATA Path is too Large\n");
			return 1;
		}
		strcpy(dataPath,xdgData);
	}

	if (catStrings(syspaths->trashPath,PATH_MAX,dataPath,"/Trash/files/")) return 1;

	if ( access(syspaths->trashPath , F_OK) < 0 ) {
		fprintf(stderr,"Trash Directory Access: %s\n", strerror(errno));
		return 1;
	}

	if (catStrings(syspaths->metaPath,PATH_MAX,dataPath,"/Trash/info/")) return 1;

	if ( access(syspaths->metaPath , F_OK) < 0 ) {
		fprintf(stderr,"Meta Directory Access: %s\n", strerror(errno));
		return 1;
	}
	return 0;
}

