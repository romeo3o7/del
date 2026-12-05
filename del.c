#define _GNU_SOURCE
#define setANDcontinue(val) { status = (val); continue; }
#include <linux/limits.h>
#include <stdlib.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include "src/include/gp.h"
#include "src/include/str.h"
#include "src/include/flg.h"
#include "src/include/structure.h"
#include "src/include/obj.h"
#include "src/include/file.h"

int main(int argc, char *argv[]) {
	if (argc == 1) {
		fprintf(stderr,"del: include an object to delete\ntry 'del -h' for more information\n");
		return EXIT_FAILURE;
	}

	SystemPaths syspaths = {0};
	if (getsyspaths(&syspaths)) return EXIT_FAILURE;

	int status = 0;
	_Bool disableFlag = 0;

	for (int i = 1; i < argc; i++) {
		char *arg = argv[i];

		if (!disableFlag) {
			int flagReturn = flagHand(&syspaths,i,argv);
			switch(flagReturn) {
				case  0: break;
				case -1: return 2;
				case  1: return 0;
				case  2: disableFlag = 1; continue;
				default: return EXIT_FAILURE;
			}
		}
		ObjectAttr obj = {0};
		if (realpath(arg,obj.objectPath) == NULL) {
			printf("del: %s\n",strerror(errno));
			setANDcontinue(2)
		}
		if (nothome(syspaths.homePath,obj.objectPath)) {
			fprintf(stderr,"del: operation not allowed\n");
			setANDcontinue(2)
		}
		if (baseName(obj.objectName,sizeof(obj.objectName),arg)) {
			fprintf(stderr,"del: base name for %s failed\n",arg);
			setANDcontinue(2)
		}
		int typestat = isDir(obj.objectPath);
		if (typestat == -1) {
			setANDcontinue(2)
		}
		else if (typestat == 1) {
			char promptbuff[512];
			snprintf(promptbuff,sizeof(promptbuff),"del: remove Directory '%s'?", obj.objectName);
			int confstatus = conf(promptbuff);
			if (confstatus != 0) {
				setANDcontinue(confstatus == 1 ? 0 : 2)
			}
		}
		if (findCandidate(&obj,&syspaths)) {
			setANDcontinue(2)
		}
		if (moveTOtrash(&obj)) {
			setANDcontinue(2)
		}
		if (createObjMDfile(&obj,&syspaths)) {
			setANDcontinue(2)
		}
	}
	return status;
 }
