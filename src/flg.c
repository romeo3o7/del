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

#define FALIED_CONTINUE { status = 1; continue; }
#define FAILED_CONTINUE_FD(x) { status = (x); close(obj->pfd); continue; }

int flagHand(SystemPaths *syspaths, ObjectAttr *obj, int index , char **args)
{
	int status = 0;
	const char *arg = args[index];
	size_t argLen = strlen(arg);
	if (argLen == 2 && arg[0] == '-' && arg[1] == '-') return DISABLE;

	index++;
	if (strcmp("-R",arg) == 0 )
	{
		if (args[index] == NULL)
		{
			fprintf(stderr,"del: specify an object to restore\n");
			return FAILURE;
		}
		while(args[index])
		{
			if (rstObj(syspaths,args[index++])) FALIED_CONTINUE
		}
		return status ? FAILURE : SUCCESS_EXIT;
	}

	else if (strcmp("-P",arg) == 0)
	{
		if (args[index] == NULL)
		{
			fprintf(stderr,"del: specify an object to remove\n");
			return FAILURE;
		}

		while(args[index] != NULL)
		{
			char *curr = args[index++];
			if (processPath(curr, obj, syspaths)) FAILED_CONTINUE_FD(1)

			char promptbuff [512];
			int buffstat = snprintf(promptbuff,sizeof(promptbuff),
					"Are You Sure? '%s' will be removed permanently",curr);

			if (buffstat < 0 || (size_t)buffstat >= sizeof(promptbuff)) FAILED_CONTINUE_FD(1)
			int confstatus = conf(promptbuff);
			if (confstatus != 0) FAILED_CONTINUE_FD(0)
			if (rmobj(obj)) FAILED_CONTINUE_FD(1)
			close(obj->pfd);
		}
		return status ? FAILURE : SUCCESS_EXIT;
	}

	else if (strcmp("-C",arg) == 0 )
	{
		const char *dirs[] = {syspaths->trashPath , syspaths->metaPath};
		int confstatus = conf("Are You Sure? all trash content will be removed");
		if (confstatus != 0) return (confstatus == 1) ? SUCCESS_CONTINUE : FAILURE;

		for (int i = 0; i < 2; i++ )
		{
			const char *cd = dirs[i];
			int fd = open(cd, O_RDONLY | O_DIRECTORY);
			if (fd < 0)
			{
				perror("open");
				return FAILURE;
			}
			int delstatus = deldir(fd);
			close(fd);
			if (delstatus) return FAILURE;
		}
		return SUCCESS_CONTINUE;
	}

	else if (strcmp("-L",arg) == 0 )
	{
		if (viewDir(syspaths->trashPath)) return FAILURE;
		return SUCCESS_CONTINUE;
	}

	else if (strcmp("--help",arg) == 0  || strcmp("-h",arg) == 0)
	{
		usage();
		return SUCCESS_CONTINUE;
	}

	fprintf(stderr,"del: flag not found\ntry 'del -h' for more information\n");
	return FAILURE;
}
