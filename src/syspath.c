#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/stat.h>
#include <errno.h>
#include <stdio.h>
#include <linux/limits.h>

#include "include/gp.h"
#include "include/syspath.h"
#include "include/objstat.h"

static int traildash(char *s, size_t strlen, size_t buffsize)
{
	if (strlen == 0 || strlen >= buffsize) return 1;
	size_t delta = buffsize - strlen;

	if (s[strlen-1] == '/')
	{
		s[strlen] = '\0';
		return 0;
	}

	if (delta > 1)
	{
		s[strlen] = '/';
		s[strlen+1] = '\0';
		return 0;
	}
	return 1;
}

static int envpathsan(const char *path)
{
	if (path[0] != '/') return 1;
	int objstat = objtype(path);
	if (objstat == -2 || objstat == 0)
	{
		fprintf(stderr,"del: ENV path '%s' is not a dirctory\n", path);
		return 1;
	}
	if (objstat == -1)
	{

		fprintf(stderr,"del: failed to locate env variable '%s': %s\n", path, strerror(errno));
		return 1;
		//if (mkdir(path,0700) == -1)
		//{
		//	fprintf(stderr,"del: failed to create '%s': %s\n", path, strerror(errno));
		//	return 1;
		//}
	}
	return 0;
}

int getsyspaths(SystemPaths *syspaths)
{
	char *envhome = getenv("HOME");
	if (!envhome || envhome[0] == '\0' || envpathsan(envhome))
	{
		fprintf(stderr,"del: User home directory not defined\n");
		return 1;
	}
	syspaths->homelen = strlen(envhome);
	if (syspaths->homelen >= PATH_MAX )
	{
		fprintf(stderr,"del: Home path too large, rejecting\n");
		return 1;
	}
	memcpy(syspaths->homePath,envhome,syspaths->homelen);
	if (traildash(syspaths->homePath,syspaths->homelen,sizeof(syspaths->homePath)))
	{
		fprintf(stderr,"del: trailing dash failed");
		return 1;
	}
	char *xdgData = getenv("XDG_DATA_HOME");
	char dataPath[PATH_MAX];
	if(!xdgData || xdgData[0] == '\0')
	{
		if (catStrings(dataPath,sizeof(dataPath),syspaths->homePath,".local/share/")) return 1;
	}
	else
	{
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

	if
	(
		catStrings(syspaths->trashPath,sizeof(syspaths->trashPath),dataPath,"Trash/files/") ||
	    catStrings(syspaths->metaPath,sizeof(syspaths->metaPath),dataPath,"Trash/info/")    ||
	    envpathsan(syspaths->trashPath)                                                     ||
		envpathsan(syspaths->metaPath)
	)
	{
		return 1;
	}

	return 0;
}

