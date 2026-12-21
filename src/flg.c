#include <string.h>
#include <stdio.h>
#include "include/flg.h"
#include "include/gp.h"
#include "include/objmorph.h"
#include "include/objstat.h"
#include "include/parser.h"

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

	else if (strcmp("-fr",arg) == 0)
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
			if (processPath(curr,syspaths,obj)) setANDcontinue(2)
			char promptbuff [512];
			int buffstat = snprintf(promptbuff,sizeof(promptbuff),"Are You Sure? '%s' will be removed permanently",curr);
			if (buffstat < 0 || (size_t)buffstat >= sizeof(promptbuff)) setANDcontinue(2)
			int confstatus = conf(promptbuff);
			if (confstatus != 0) continue;
			if (rmobj(obj->objpath)) setANDcontinue(2)
		}
		return status;
	}

	else if (strcmp("-clr",arg) == 0 )
	{
		const char *dirs[] = {syspaths->trashPath , syspaths->metaPath};
		int confstatus = conf("Are You Sure? all trash content will be removed");
		if (confstatus != 0) return (confstatus == 1) ? 0 : 2;
		for (int i = 0; i < 2; i++ )
		{
			const char *cd = dirs[i];
			if(clrdir(cd)) return 2;
		}
		return 0;
	}

	else if (strcmp("-ls",arg) == 0 )
	{
		if (viewDir(syspaths->trashPath)) return 2;
		return 0;
	}

	fprintf(stderr,"del: flag not found\ntry 'del -h' for more information\n");
	return 2;
}
