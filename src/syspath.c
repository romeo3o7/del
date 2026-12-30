#include <errno.h>
#include <error.h>
#include <linux/limits.h>
#include <stdlib.h>
#include <string.h>

#include "include/gp.h"
#include "include/path.h"
#include "include/syspath.h"

static int traildash(char *s, size_t strlen, size_t buffsize)
{
	if (strlen == 0 || strlen >= buffsize)
		return 1;
	size_t delta = buffsize - strlen;

	if (s[strlen - 1] == '/')
	{
		s[strlen] = '\0';
		return 0;
	}

	if (delta > 1)
	{
		s[strlen] = '/';
		s[strlen + 1] = '\0';
		return 0;
	}
	return 1;
}

int getsyspaths(SystemPaths *syspaths)
{
	char *envhome = getenv("HOME");
	if (!envhome || envhome[0] == '\0' || envhome[0] != '/')
	{
		error(0, 0, "User home directory not properly defined");
		return 1;
	}
	int homefd = opendir_nolink(AT_FDCWD, 0, envhome);
	if (homefd < 0)
	{
		error(0, errno, "opening HOME '%s' failed", envhome);
		return 1;
	}
	if (getfdpath(homefd, syspaths->homePath, sizeof(syspaths->homePath)))
		ABORT_CLEAN(homefd)

	close(homefd);

	syspaths->homelen = strlen(syspaths->homePath);
	if (traildash(syspaths->homePath, syspaths->homelen, sizeof(syspaths->homePath)))
	{
		error(0, 0, "trailing dash failed");
		return 1;
	}
	// -------------------------------

	char *xdgData = getenv("XDG_DATA_HOME");
	char dataPath[PATH_MAX];
	if (!xdgData || xdgData[0] == '\0' || xdgData[0] != '/')
	{
		if (catStrings(dataPath, sizeof(dataPath), syspaths->homePath, ".local/share/"))
			return 1;
	}
	else
	{
		size_t xdgSize = strlen(xdgData);
		if (xdgSize >= sizeof(dataPath))
		{
			error(0, 0, "XDG_DATA Path is too Large");
			return 1;
		}
		memcpy(dataPath, xdgData, xdgSize);
		if (traildash(dataPath, xdgSize, sizeof(dataPath)))
		{
			error(0, 0, "trailing dash failed");
			return 1;
		}
	}
	// -------------------------------

	if (catStrings(syspaths->trashPath, sizeof(syspaths->trashPath), dataPath, "Trash/files/") ||
		catStrings(syspaths->metaPath, sizeof(syspaths->metaPath), dataPath, "Trash/info/"))
		return 1;

	syspaths->trashfd = opendir_nolink(AT_FDCWD, 1, syspaths->trashPath);
	syspaths->metafd = opendir_nolink(AT_FDCWD, 1, syspaths->metaPath);
	if (syspaths->trashfd < 0 || syspaths->metafd < 0)
	{
		error(0, errno, "opening Trash directories '%s' failed", envhome);
		return 1;
	}
	return 0;
}
