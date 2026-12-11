#define setANDcontinue(val) { status = (val); continue; }
#include <linux/limits.h>
#include <stdlib.h>
#include <errno.h>
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include "src/include/gp.h"
#include "src/include/path.h"
#include "src/include/flg.h"
#include "src/include/structure.h"
#include "src/include/objmorph.h"
#include "src/include/objstat.h"
#include "src/include/file.h"

int main(int argc, char *argv[]) {
	if (argc == 1) {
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

	SystemPaths syspaths = {0};
	if (getsyspaths(&syspaths)) return EXIT_FAILURE;

	int status = 0;
	int disableFlag = 0;

	for (int i = 1; i < argc; i++) {
		char *arg = argv[i];
		ObjectAttr obj = {0};
		if (disableFlag == 0 && arg[0] == '-') {
			int flagReturn = flagHand(&syspaths,&obj,i,argv);
			switch(flagReturn) {
				case  0: return 0;
				case  1: disableFlag = 1; continue;
				case  2: default: return EXIT_FAILURE;
			}
		}
		if (processPath(arg,&syspaths,&obj)) {
			setANDcontinue(1)
		}
		int typestat = objtype(obj.objectPath);
		if (typestat == -1) {
			setANDcontinue(1)
		}
		else if (typestat == 1) {
			char promptbuff[512];
			int buffstat = snprintf(promptbuff,sizeof(promptbuff),"del: remove Directory '%s'?", obj.objectName);
			if (buffstat < 0 || (size_t)buffstat >= sizeof(promptbuff)) {
				setANDcontinue(1)
			}
			int confstatus = conf(promptbuff);
			if (confstatus == -1) {
				setANDcontinue(1)
			}
			else if (confstatus ==  1) continue;
		}
		if (findTrashCandidate(&obj,&syspaths)) {
			setANDcontinue(1)
		}
		if (createObjMDfile(&obj,&syspaths)) {
			setANDcontinue(1)
		}
		if (moveTo(obj.objectPath,obj.newObjectPath)) {
			fprintf(stderr,"del: failed to move '%s'-> %s\n",obj.objectName,strerror(errno));
			if (unlink(obj.mdfilepath)) {
				fprintf(stderr,"del: failed to remove orphaned '%s' -> %s",obj.mdfilepath, strerror(errno));
			}
			setANDcontinue(1)
		}
	}
	return status;
 }
