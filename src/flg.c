#include <error.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "include/flg.h"
#include "include/gp.h"
#include "include/objstat.h"
#include "include/path.h"
#include "include/restore.h"
#include "include/rmdir.h"
#include "include/structure.h"

int flagHand(SystemPaths *syspaths, ObjectAttr *obj, int index, char **args)
{
	const char *arg = args[index];
	int status = 0;
	size_t argLen = strlen(arg);
	if (argLen == 2 && arg[0] == '-' && arg[1] == '-')
		return DISABLE;

	index++;
	if (strcmp("-r", arg) == 0)
	{
		if (args[index] == NULL)
		{
			error(0, 0, "specify an object to restore");
			return FAILURE;
		}
		while (args[index])
		{
			if (rstObj(syspaths, obj, args[index++]))
				ABORT_ITERATION(status, 1)
		}
		return status ? FAILURE : SUCCESS_EXIT;
	}

	else if (strcmp("-p", arg) == 0)
	{
		if (args[index] == NULL)
		{
			error(0, 0, "specify an object to remove");
			return FAILURE;
		}

		while (args[index] != NULL)
		{
			char *curr = args[index++];
			if (processPath(curr, obj, syspaths))
				ABORT_ITERATION_CLEAN(obj->pfd, status, 1)

			char promptbuff[512];
			int buffstat = snprintf(promptbuff, sizeof(promptbuff),
									"Are You Sure? '%s' will be removed permanently", curr);

			if (buffstat < 0 || (size_t)buffstat >= sizeof(promptbuff))
				ABORT_ITERATION_CLEAN(obj->pfd, status, 1)
			int confstatus = conf(promptbuff);
			if (confstatus != 0)
				ABORT_ITERATION_CLEAN(obj->pfd, status, 1)
			if (rmobj(obj))
				ABORT_ITERATION_CLEAN(obj->pfd, status, 1)
			close(obj->pfd);
		}
		return status ? FAILURE : SUCCESS_EXIT;
	}

	else if (strcmp("-c", arg) == 0)
	{
		int dirs[] = { syspaths->metafd, syspaths->trashfd };
		int confstatus = conf("Are You Sure? all trash content will be removed");
		if (confstatus != 0)
			return (confstatus == 1) ? SUCCESS_CONTINUE : FAILURE;

		for (int i = 0; i < 2; i++)
		{
			int fd = dirs[i];
			if (lseek(fd, 0, SEEK_SET))
				return 1;
			int delstatus = deldir(fd);
			if (delstatus)
				return FAILURE;
		}
		return SUCCESS_CONTINUE;
	}

	else if (strcmp("-l", arg) == 0)
	{
		if (viewDir(syspaths->trashPath))
			return FAILURE;
		return SUCCESS_CONTINUE;
	}

	else if (strcmp("--help", arg) == 0 || strcmp("-h", arg) == 0)
	{
		usage();
		return SUCCESS_CONTINUE;
	}

	error(0, 0, "del: flag not found\ntry 'del -h' for more information");
	return FAILURE;
}
