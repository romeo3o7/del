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
#include "src/include/obj.h"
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
		if (disableFlag == 0 && arg[0] == '-') {
			int flagReturn = flagHand(&syspaths,i,argv);
			switch(flagReturn) {
				case  0: return 0;
				case  1: disableFlag = 1; continue;
				case  2: default: return EXIT_FAILURE;
			}
		}
		ObjectAttr obj = {0};
		if (realpath(arg,obj.objectPath) == NULL) {
			printf("del: Failed to locate '%s' -> %s\n",arg,strerror(errno));
			setANDcontinue(1)
		}
		if (nothome(syspaths.homePath,obj.objectPath)) {
			fprintf(stderr,"del: Operation not allowed -> Interaction outside HOME is not allowed\n");
			setANDcontinue(1)
		}
		if (baseName(obj.objectName,sizeof(obj.objectName),arg)) {
			fprintf(stderr,"del: base name for '%s failed\n",arg);
			setANDcontinue(1)
		}
		int typestat = objtype(obj.objectPath);
		if (typestat == -1) {
			setANDcontinue(1)
		}
		else if (typestat == 1) {
			char promptbuff[512];
			snprintf(promptbuff,sizeof(promptbuff),"del: remove Directory '%s'?", obj.objectName);
			int confstatus = conf(promptbuff);
			if (confstatus == -1) setANDcontinue(1)
			else if (confstatus ==  1) continue;
		}
		if (findTrashCandidate(&obj,&syspaths)) {
			setANDcontinue(1)
		}
		if (createObjMDfile(&obj,&syspaths)) {
			setANDcontinue(1)
		}
		if (mvTotrash(&obj)) {
			if (unlink(obj.mdfilepath)) {
				fprintf(stderr,"del: failed to remove orphaned '%s' -> %s",obj.mdfilepath, strerror(errno));
			}
			setANDcontinue(1)
		}
	}
	return status;
 }
