#include <string.h>
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>

#include "include/flg.h"
#include "include/gp.h"
#include "include/restore.h"
#include "include/objstat.h"
#include "include/path.h"
#include "include/rmdir.h"

#define REMOVE_FAILED_CONTINUE { status = 1; close(obj->pfd); continue; }

// 0 succesful flag, 1 to disable flags, 2 flag failed or not found
int flagHand(SystemPaths *syspaths, ObjectAttr *obj, int index , char **args)
{
	const char *arg = args[index];
	size_t argLen = strlen(arg);
	if (argLen == 2 && arg[0] == '-' && arg[1] == '-') return 1;

	index++;
	if (strcmp("-R",arg) == 0 )
	{
		if (args[index] == NULL)
		{
			fprintf(stderr,"del: specify an object to restore\n");
			return 2;
		}
		while(args[index])
		{
			if (rstObj(syspaths,args[index++])) return 2;
		}
		return 0;
	}

	else if (strcmp("-P",arg) == 0)
	{
		int status = 0;
		if (args[index] == NULL)
		{
			fprintf(stderr,"del: specify an object to remove\n");
			return 2;
		}

		while(args[index] != NULL)
		{
			char *curr = args[index++];
			if (processPath(curr, obj, syspaths)) REMOVE_FAILED_CONTINUE
			char promptbuff [512];
			int buffstat = snprintf(promptbuff,sizeof(promptbuff),"Are You Sure? '%s' will be removed permanently",curr);
			if (buffstat < 0 || (size_t)buffstat >= sizeof(promptbuff)) REMOVE_FAILED_CONTINUE
			int confstatus = conf(promptbuff);
			if (confstatus != 0) continue;
			if (rmobj(obj)) REMOVE_FAILED_CONTINUE
		}
		return status ? 2 : 0;
	}

	else if (strcmp("-C",arg) == 0 )
	{
		const char *dirs[] = {syspaths->trashPath , syspaths->metaPath};
		int confstatus = conf("Are You Sure? all trash content will be removed");
		if (confstatus != 0) return (confstatus == 1) ? 0 : 2;
		for (int i = 0; i < 2; i++ )
		{
			const char *cd = dirs[i];
			int fd = open(cd, O_RDONLY | O_DIRECTORY);
			if (fd < 0)
			{
				perror("open");
				return 2;
			}
			int delstatus = deldir(fd);
			close(fd);
			if (delstatus) return 2;
		}
		return 0;
	}

	else if (strcmp("-L",arg) == 0 )
	{
		if (viewDir(syspaths->trashPath)) return 2;
		return 0;
	}

	else if (strcmp("--help",arg) == 0  || strcmp("-h",arg) == 0)
	{
		usage();
		return 0;
	}

	fprintf(stderr,"del: flag not found\ntry 'del -h' for more information\n");
	return 2;
}
