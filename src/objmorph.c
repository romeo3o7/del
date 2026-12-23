#define _GNU_SOURCE
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <unistd.h>
#include <stdio.h>

#include "include/file.h"
#include "include/path.h"
#include "include/objmorph.h"
#include "include/gp.h"


int rstObj(SystemPaths *syspaths, const char* arg)
{
	char objname    [NAME_MAX];
	char objmdpath  [PATH_MAX];
	char objtshpath [PATH_MAX];
	char objoldpath [PATH_MAX];
	if (mybasename(arg, objname,sizeof(objname)))
	{
		fprintf(stderr,"del: base name for '%s failed\n",arg);
		return 1;
	}

	if (catStrings(objtshpath, sizeof(objtshpath), syspaths->trashPath,objname)) return 1;
	int bw = snprintf(objmdpath, sizeof(objmdpath), "%s%s.trashinfo" , syspaths->metaPath, objname);
	if (bw < 0 || (size_t)bw >= sizeof(objmdpath)) return 1;

	if (parsemdfile(objmdpath,objoldpath,sizeof(objoldpath))) return 1;

	if (renameat2(AT_FDCWD, objtshpath,AT_FDCWD,objoldpath,RENAME_NOREPLACE))
	{
		fprintf(stderr,"del: restoring failed: %s\n",strerror(errno));
		return 1;
	}
	if (unlink(objmdpath) < 0)
	{
		fprintf(stderr,"del: removing md file failed: %s\n",strerror(errno));
		return 1;
	}
	printf("Sucessfully restored '%s' to '%s'\n", objname, objoldpath);
	return 0;
}

