#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>
#include <error.h>

#include "src/include/gp.h"
#include "src/include/syspath.h"
#include "src/include/path.h"
#include "src/include/flg.h"
#include "src/include/structure.h"
#include "src/include/objstat.h"

int main(int argc, char *argv[])
{
	program_invocation_name = "del";
	if (argc == 1)
		error(1, 0, "include an object to delete\ntry 'del -h' for more information");

	if (strcmp("--help", argv[1]) == 0 || strcmp("-h", argv[1]) == 0)
	{
		usage();
		return 0;
	}

	ObjectAttr obj = { 0 };
	SystemPaths syspaths = { 0 };
	if (getsyspaths(&syspaths))
		return 1;

	int status = 0;
	int disableFlag = 0;

	for (int i = 1; i < argc; i++)
	{
		char *arg = argv[i];
		if (disableFlag == 0 && arg[0] == '-')
		{
			switch (flagHand(&syspaths, &obj, i, argv))
			{
				case SUCCESS_EXIT:
					return 0;
				case SUCCESS_CONTINUE:
					continue;
				case DISABLE:
					disableFlag = 1;
					continue;
				case FAILURE:
				default:
					return 1;
			}
		}

		if (processPath(arg, &obj, &syspaths))
			ABORT_ITERATION_CLEAN(obj.pfd, status, 1)

		if (obj.objtype == 1)
		{
			char promptbuff[512];
			int buffstat = snprintf(promptbuff, sizeof(promptbuff), "del: remove Directory '%s'?",
									obj.objname);
			if (buffstat < 0 || (size_t)buffstat >= sizeof(promptbuff))
				ABORT_ITERATION_CLEAN(obj.pfd, status, 1)

			int confstatus = conf(promptbuff);
			if (confstatus == -1)
				ABORT_ITERATION_CLEAN(obj.pfd, status, 1)
			else if (confstatus == 1)
				ABORT_ITERATION_CLEAN(obj.pfd, status, 1)
		}

		if (findTrashCandidate(&obj, &syspaths) || createmdfile(&obj, &syspaths))
			ABORT_ITERATION_CLEAN(obj.pfd, status, 1)

		if (renameat2(obj.pfd, obj.objname, syspaths.trashfd, obj.objtshname, RENAME_NOREPLACE))
		{
			error(0, 0, "failed to move '%s'", obj.objname);

			if (unlinkat(syspaths.metafd, obj.objmdname, 0))
				error(0, 0, "failed to remove orphaned '%s'", obj.objmdname);

			ABORT_ITERATION_CLEAN(obj.pfd, status, 1)
		}
		close(obj.pfd);
	}
	return status;
}
