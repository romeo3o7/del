#include <string.h>
#include <stdio.h>
#include "include/flg.h"
#include "include/gp.h"
#include "include/obj.h"

// 0 succesful flag, 1 to disable flags, 2 flag failed or not found
int flagHand(SystemPaths *syspaths, int index , char **args)
{
	const char *arg = args[index];
	size_t argLen = strlen(arg);
	if (argLen == 2 && arg[0] == '-' && arg[1] == '-') return 1;

	index++;
	if (strcmp("-restore",arg) == 0 ) {
		if (args[index] == NULL) {
			fprintf(stderr,"del: specify an object to restore\n");
			return 2;
		}
		while(args[index]) {
			if (rstObj(syspaths,args[index++])) return 2;
		}
		return 0;
	}

	else if (strcmp("-fr",arg) == 0) {
		if (args[index] == NULL) {
			fprintf(stderr,"del: specify an object to remove\n");
			return 2;
		}

		while(args[index] != NULL) {
			if (rmobj(args[index++])) return 2;
		}
		return 0;
	}

	else if (strcmp("-clr",arg) == 0 ) {
		const char *dirs[] = {syspaths->trashPath , syspaths->metaPath};
		int confstatus = conf("Are You Sure? All Trash Content Will be Removed");
		if (confstatus != 0) return confstatus;

		for (int i = 0; i < 2; i++ ) {
			const char *cd = dirs[i];
			if(clrdir(cd)) return 2;
		}
		return 0;
	}

	else if (strcmp("-ls",arg) == 0 ) {
		if (viewDir(syspaths->trashPath)) return 2;
		return 0;
	}

	else if (strcmp("-help",arg) || strcmp("--help",arg) == 0 || strcmp("-h",arg) == 0) {
		usage();
		return 0;
	}

	fprintf(stderr,"del: flag not found\ntry 'del -h' for more information\n");
	return 2;
}
