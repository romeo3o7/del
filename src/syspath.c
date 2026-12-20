#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdio.h>
#include <linux/limits.h>
#include "include/gp.h"
#include "include/path.h"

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

int getsyspaths(SystemPaths *syspaths)
{
	char *envhome = getenv("HOME");
	if (!envhome || envhome[0] == '\0' )
	{
		fprintf(stderr,"del: User home directory not defined\n");
		return 1;
	}
	size_t envsize = strlen(envhome);
	if (envsize >= PATH_MAX )
	{
		fprintf(stderr,"del: Home path too large, rejecting\n");
		return 1;
	}
	memcpy(syspaths->homePath,envhome,envsize);
	if (traildash(syspaths->homePath,envsize,sizeof(syspaths->homePath)))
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

	if (catStrings(syspaths->trashPath,sizeof(syspaths->trashPath),dataPath,"Trash/files/")) return 1;

	if (access(syspaths->trashPath , F_OK) < 0 )
	{
		fprintf(stderr,"del: Trash directory not found\n");
		return 1;
	}

	if (catStrings(syspaths->metaPath,sizeof(syspaths->metaPath),dataPath,"Trash/info/")) return 1;

	if (access(syspaths->metaPath , F_OK) < 0 )
	{
		fprintf(stderr,"del: Meta directory not found\n");
		return 1;
	}
	return 0;
}

