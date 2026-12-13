#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <unistd.h>
#include <stdio.h>
#include <linux/limits.h>
#include "include/gp.h"
#include "include/path.h"

int mybaseName(char *dest, size_t destSize, const char *arg)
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
	if (delta >= destSize - sizeof(".100.trashinfo")) return 1;
    memcpy(dest, arg + left, delta);
    dest[delta] = '\0';
    return 0;
}

static int istrashpath(const char *trash, const char *path)
{
	// refuse
	size_t trashlen = strlen(trash) - (sizeof("/files/") - sizeof((char)'\0'));
	return strncmp(trash,path,trashlen) == 0 &&
		(path[trashlen] == '\0' || path[trashlen] == '/');
}

static int ishomepath(const char *home, const char *path)
{
	// accept
	size_t homelen = strlen(home);
	return strncmp(home,path,homelen);
}

int processPath(const char *suppliedPath,SystemPaths *syspaths,ObjectAttr *obj )
{
	if (realpath(suppliedPath,obj->objectPath) == NULL) {
		printf("del: Failed to locate '%s' -> %s\n",suppliedPath,strerror(errno));
		return 1;
	}
	if (ishomepath(syspaths->homePath,obj->objectPath)  ||
		istrashpath(syspaths->trashPath,obj->objectPath) )
	{

		fprintf(stderr,"del: Operation not allowed\n");
		return 1;
	}
	if (mybaseName(obj->objectName,sizeof(obj->objectName),suppliedPath)) {
		fprintf(stderr,"del: base name for '%s failed\n",suppliedPath);
		return 1;
	}
	return 0;
}

static int traildash(char *s, size_t strlen, size_t buffsize)
{
	if (strlen == 0 || strlen >= buffsize) return 1;
	size_t delta = buffsize - strlen;

	if (s[strlen-1] == '/') {
		s[strlen] = '\0';
		return 0;
	}

	if (delta > 1) {
		s[strlen] = '/';
		s[strlen+1] = '\0';
		return 0;
	}
	return 1;
}

int getsyspaths(SystemPaths *syspaths)
{
	char *envhome = getenv("HOME");
	if (!envhome || envhome[0] == '\0' ) {
		fprintf(stderr,"del: User home directory not defined\n");
		return 1;
	}
	size_t envsize = strlen(envhome);
	if (envsize >= PATH_MAX ) {
		fprintf(stderr,"del: Home path too large, rejecting\n");
		return 1;
	}
	memcpy(syspaths->homePath,envhome,envsize);
	if (traildash(syspaths->homePath,envsize,sizeof(syspaths->homePath))) {
		fprintf(stderr,"del: trailing dash failed");
		return 1;
	}
	char *xdgData = getenv("XDG_DATA_HOME");
	char dataPath[PATH_MAX];
	if(!xdgData || xdgData[0] == '\0') {
		if (catStrings(dataPath,sizeof(dataPath),syspaths->homePath,".local/share/")) return 1;
	} else {
		size_t xdgSize = strlen(xdgData);
		if (xdgSize >= sizeof(dataPath)) {
			fprintf(stderr,"del: XDG_DATA Path is too Large\n");
			return 1;
		}
		memcpy(dataPath,xdgData,xdgSize);
		if (traildash(dataPath,xdgSize,sizeof(dataPath))) {
			fprintf(stderr,"del: trailing dash failed");
			return 1;
		}
	}

	if (catStrings(syspaths->trashPath,sizeof(syspaths->trashPath),dataPath,"Trash/files/")) return 1;

	if (access(syspaths->trashPath , F_OK) < 0 ) {
		fprintf(stderr,"del: Trash directory not found\n");
		return 1;
	}

	if (catStrings(syspaths->metaPath,sizeof(syspaths->metaPath),dataPath,"Trash/info/")) return 1;

	if (access(syspaths->metaPath , F_OK) < 0 ) {
		fprintf(stderr,"del: Meta directory not found\n");
		return 1;
	}
	return 0;
}

