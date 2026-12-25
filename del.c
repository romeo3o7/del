#define _GNU_SOURCE
#include <fcntl.h>
#include <stdlib.h>
#include <errno.h>
#include <stdio.h>
#include <unistd.h>
#include <string.h>

#include "src/include/gp.h"
#include "src/include/syspath.h"
#include "src/include/path.h"
#include "src/include/file.h"
#include "src/include/flg.h"
#include "src/include/structure.h"
#include "src/include/objstat.h"

#define FAILED_CONTINUE { status = 1; close(obj.pfd); continue; }

int main(int argc, char *argv[]) {
	if (argc == 1)
	{
		fprintf(stderr,"del: include an object to delete\ntry 'del -h' for more information\n");
		return EXIT_FAILURE;
	}

	if (strcmp("-help", argv[1]) == 0  ||
		strcmp("--help",argv[1]) == 0  ||
		strcmp("-h",    argv[1]) == 0)
	{
		usage();
		return 0;
	}

	ObjectAttr obj = {0};
	SystemPaths syspaths = {0};
	if (getsyspaths(&syspaths)) return EXIT_FAILURE;

	int status = 0;
	int disableFlag = 0;

	for (int i = 1; i < argc; i++)
	{
		char *arg = argv[i];
		if (disableFlag == 0 && arg[0] == '-')
		{
			int flagReturn = flagHand(&syspaths,&obj,i,argv);
			switch(flagReturn)
			{
				case  0: return 0;
				case  1: disableFlag = 1; continue;
				case  2: default: return EXIT_FAILURE;
			}
		}

		if (processPath(arg, &obj, &syspaths)) FAILED_CONTINUE

		else if (obj.objtype == 1)
		{
			char promptbuff[512];
			int buffstat = snprintf(promptbuff,sizeof(promptbuff),"del: remove Directory '%s'?", obj.objname);
			if (buffstat < 0 || (size_t)buffstat >= sizeof(promptbuff)) FAILED_CONTINUE
			int confstatus = conf(promptbuff);
			if (confstatus == -1) FAILED_CONTINUE

			else if (confstatus ==  1)
			{
				close(obj.pfd);
				continue;
			}
		}

		if (findTrashCandidate(&obj,&syspaths) || createmdfile(&obj)) FAILED_CONTINUE


		if (renameat2(obj.pfd, obj.objname, AT_FDCWD, obj.objtshpath, RENAME_NOREPLACE))
		{
			fprintf(stderr,"del: failed to move '%s'-> %s\n",obj.objname,strerror(errno));
			if (unlink(obj.objmdpath))
			{
				fprintf(stderr,"del: failed to remove orphaned '%s' -> %s\n",obj.objmdpath, strerror(errno));
			}
			FAILED_CONTINUE
		}
		close(obj.pfd);
	}
	close(obj.pfd);
	return status;
 }
