#include <string.h>
#include <errno.h>
#include <stdlib.h>
#include <stdio.h>
#include <linux/limits.h>

#include "include/gp.h"
#include "include/syspath.h"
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
	if (!envhome || envhome[0] == '\0' || envhome[0] != '/')
	{
		fprintf(stderr,"del: User home directory not properly defined\n");
		return 1;
	}
	int homefd = opendir_nolink(AT_FDCWD,0,envhome);
	if (homefd < 0)
	{
		fprintf(stderr,"deL: obtaining user home directory '%s' failed: %s\n" , envhome, strerror(errno));
		return 1;
	}
	if (getfdpath(homefd, syspaths->homePath, sizeof(syspaths->homePath))) ABORT_CLEAN(homefd)

	close(homefd);

	syspaths->homelen = strlen(syspaths->homePath);
	if (traildash(syspaths->homePath,syspaths->homelen,sizeof(syspaths->homePath)))
	{
		fprintf(stderr,"del: trailing dash failed");
		return 1;
	}
	// -------------------------------

	char *xdgData = getenv("XDG_DATA_HOME");
	char dataPath[PATH_MAX];
	if(!xdgData || xdgData[0] == '\0' || xdgData[0] != '/')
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
	// -------------------------------

	if (
		catStrings(syspaths->trashPath,sizeof(syspaths->trashPath),dataPath,"Trash/files/") ||
	    catStrings(syspaths->metaPath,sizeof(syspaths->metaPath),dataPath,"Trash/info/")
	) return 1;

	syspaths->trashfd = opendir_nolink(AT_FDCWD, 1, syspaths->trashPath);
	syspaths->metafd = opendir_nolink(AT_FDCWD, 1, syspaths->metaPath);
	if (syspaths->trashfd < 0 || syspaths->metafd < 0)
	{
		fprintf(stderr,"deL: obtaining trash directory failed: %s\n" , strerror(errno));
		return 1;
	}

	return 0;
}

