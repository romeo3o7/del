#define _GNU_SOURCE
#define setANDcontinue(val) { status = (val); continue; }
#include <linux/limits.h>
#include <stdlib.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
int isDir(const char *obj);
int conf(const char *prompt);
int nothome(char *home,char *path);
int baseName(char *dest, size_t destSize, char *arg);
int flagHand(char *trashPath, char* metaPath, int index , char **args);
int catStrings(char *dest, size_t destSize, const char *s1, const char *s2);
int objmd(const char *metaPath , const char *objectTrashName ,const char *objectPath);
int gettrash(char *trashPath, char *metaPath, char *homepath);

int main(int argc, char *argv[]) {
	if (argc == 1) {
		fprintf(stderr,"del: include an object to delete\ntry 'del -h' for more information\n");
		return EXIT_FAILURE;
	}

	char trashPath[PATH_MAX];
	char metaPath[PATH_MAX];
	char homePath[PATH_MAX];
	if (gettrash(trashPath,metaPath,homePath)) return EXIT_FAILURE;

	int status = 0;
	_Bool disableFlag = 0;

	for (int i = 1; i < argc; i++) {
		char *arg = argv[i];

		if (!disableFlag) {
			int flagReturn = flagHand(trashPath,metaPath,i,argv);
			switch(flagReturn) {
				case  0: break;
				case -1: return 2;
				case  1: return 0;
				case  2: disableFlag = 1; continue;
				default: return EXIT_FAILURE;
			}
		}

		char objectPath      [PATH_MAX];
		char newObjectPath   [PATH_MAX];
		char objectName      [NAME_MAX];
		char candidateName   [NAME_MAX];

		if (realpath(arg,objectPath) == NULL) {
			printf("del: %s\n",strerror(errno));
			setANDcontinue(2)
		}
		if (nothome(homePath,objectPath)) {
			fprintf(stderr,"del: operation not allowed\n");
			setANDcontinue(2)
		}
		if (baseName(objectName,sizeof(objectName),arg)) {
			fprintf(stderr,"del: base name for %s failed\n",arg);
			setANDcontinue(2)
		}
		int typestat = isDir(objectPath);
		if (typestat == -1) {
			setANDcontinue(2)
		}
		else if (typestat == 1) {
			char promptbuff[512];
			snprintf(promptbuff,sizeof(promptbuff),"del: remove Directory '%s'?", objectName);
			int confstatus = conf(promptbuff);
			if (confstatus != 0) {
				setANDcontinue(confstatus == 1 ? 0 : 2)
			}
		}
		strcpy(candidateName,objectName);
		size_t uniqueValue = 1;
		while(1) {
			if (catStrings(newObjectPath, sizeof(newObjectPath), trashPath,candidateName)) return EXIT_FAILURE;
			if (renameat2(0,objectPath,0,newObjectPath,RENAME_NOREPLACE) == 0) break;
			if (errno == EEXIST) {
				char id[32];
				snprintf(id,sizeof(id),".%zu" , uniqueValue++);
				if (catStrings(candidateName, sizeof(candidateName),objectName , id )) return EXIT_FAILURE;
				continue;
			}
			fprintf(stderr,"del: failed to move''%s': %s\n",objectName,strerror(errno));
			return EXIT_FAILURE;
		}

		if (objmd(metaPath,candidateName,objectPath)) {
			setANDcontinue(2)
		}
	}

	return status;
 }
