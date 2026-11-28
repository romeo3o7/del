#define _GNU_SOURCE
#include <linux/limits.h>
#include <stdlib.h>
#include <errno.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>
int isDir(const char *obj);
int conf(const char *prompt);
int malname(char *name);
int baseName(char *dest, size_t destSize, char *arg);
int flagHand(char *trashPath, char* metaPath, int index , char **args);
int objmd(const char *metaPath , const char *objectTrashName ,const char *objectPath);
int catStrings(char *dest, size_t destSize, const char *s1, const char *s2);

int main(int argc, char *argv[]) {
	if (argc == 1) {
		fprintf(stderr,"include an object to delete\ntry 'del -h' for more information\n");
		return EXIT_FAILURE;
	}

	char path[PATH_MAX];
	if (getcwd(path , sizeof path) == NULL) {
		fprintf(stderr,"getcwd: %s\n", strerror(errno));
		return EXIT_FAILURE;
	}

	size_t size = strlen(path);
	if (size + 2 > sizeof(path)) {
		fprintf(stderr,"slash will overflow\n");
		return EXIT_FAILURE;
	}
	path[size] = '/';
	path[size + 1] = '\0';

	char dataPath[PATH_MAX];

	char *xdgData = getenv("XDG_DATA_HOME");

	if(!xdgData) {
		char *homePath = getenv("HOME");
		if (!homePath) return EXIT_FAILURE;
		if (catStrings(dataPath,sizeof(dataPath),homePath,"/.local/share")) return EXIT_FAILURE;
	} else {
		size_t xdgSize = strlen(xdgData);
		if (xdgSize >= sizeof(dataPath)) {
			fprintf(stderr,"XDG_DATA Path is too Large\n");
			return EXIT_FAILURE;
		}
		strcpy(dataPath,xdgData);
	}

	char trashPath[PATH_MAX];
	if (catStrings(trashPath,sizeof(trashPath),dataPath,"/Trash/files/")) return EXIT_FAILURE;

	if ( access(trashPath , F_OK) < 0 ) {
		fprintf(stderr,"Trash Directory Access: %s\n", strerror(errno));
		return EXIT_FAILURE;
	}

	char metaPath[PATH_MAX];
	if (catStrings(metaPath,sizeof(metaPath),dataPath,"/Trash/info/")) return EXIT_FAILURE;

	if ( access(metaPath , F_OK) < 0 ) {
		fprintf(stderr,"Meta Directory Access: %s\n", strerror(errno));
		return EXIT_FAILURE;
	}

	_Bool disableFlag = 0;
	int status = 0;
	for (int i = 1; i < argc; i++) {
		char *arg = argv[i];

		if (!disableFlag) {
			int flagReturn = flagHand(trashPath,metaPath,i,argv);
			switch(flagReturn) {
				case  0: break;
				case -1: return 2;
				case  1: return 0;
				case  2: disableFlag = 1; continue;
				default: return 1;
			}
		}

		char objectPath      [PATH_MAX];
		char newObjectPath   [PATH_MAX];
		char objectName      [NAME_MAX];
		char candidateName   [NAME_MAX];

		// abslute path
		if ( arg[0] == '/' ) {
			size_t alen = strlen(arg);
			if (alen >= sizeof(objectPath)) {
				fprintf(stderr,"full path Argument is too Large\n");
				status = 2;
				continue;
			}
			strcpy(objectPath,arg);

		} else {
			if (catStrings(objectPath,sizeof(objectPath) , path,arg)) {
				status = 2;
				continue;
			}
		}

		if (baseName(objectName,sizeof(objectName),arg)) {
			fprintf(stderr,"base name for %s failed\n",arg);
			status = 2;
			continue;
		}

		if (malname(objectName)) {
			fprintf(stderr,"possible malcoius name: %s\n",arg);
			status = 2;
			continue;
		}

		int typestat = isDir(objectPath);
		if (typestat == -1) {
			status = 2;
			continue;
		} else if (typestat == 1) {
			char promptbuff[512];
			snprintf(promptbuff,sizeof(promptbuff),"del: remove Directory '%s'?", objectName);
			int confstatus = conf(promptbuff);
			if (confstatus != 0) {
				status = confstatus == 1 ? 0 : 2;
				continue;
			}
		}
		strcpy(candidateName,objectName);
		size_t uniqueValue = 1;
		while(1) {
			if (catStrings(newObjectPath, sizeof(newObjectPath), trashPath,candidateName)) return 1;
			if (renameat2(0,objectPath,0,newObjectPath,RENAME_NOREPLACE) == 0) break;
			if (errno == EEXIST) {
				char id[32];
				snprintf(id,sizeof(id),".%zu" , uniqueValue++);
				if (catStrings(candidateName, sizeof(candidateName),objectName , id )) return 1;
				continue;
			}
			fprintf(stderr,"failed to move''%s': %s\n",objectName,strerror(errno));
			return 1;
		}

		if (objmd(metaPath,candidateName,objectPath)) {
			status = 2;
			continue;
		}
	}

	return status;
 }
