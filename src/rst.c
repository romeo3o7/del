#define _GNU_SOURCE
#include <fcntl.h>
#include <errno.h>
#include <dirent.h>
#include <string.h>
#include <unistd.h>
#include <stdio.h>
int malname(char *name);
int rsobj(char *arg, char *trash, char* meta);
int catStrings(char *dest, size_t destSize, const char *s1, const char *s2);

int rsobj(char *arg, char *trash, char* meta) {
	if (malname(arg)) {
		fprintf(stderr,"possible malcoius name\n");
		return 1;
	}

	char objmdfile    [NAME_MAX];
	char objmdPath    [PATH_MAX];
	char objTrashPath [PATH_MAX];
	if (catStrings(objTrashPath,sizeof(objTrashPath),trash,arg)) return 1;
	if (catStrings(objmdfile,sizeof(objmdfile),arg,".trashinfo")) return 1;
	if (catStrings(objmdPath,sizeof(objmdPath),meta,objmdfile)) return 1;

	if (access(objTrashPath,F_OK) == -1) {
		fprintf(stderr,"access: %s\n",strerror(errno));
		return 1;
	}

	int fd = open(objmdPath,O_RDONLY);
	if (fd < 0) {
		fprintf(stderr,"%s: %s\n","restore->open",strerror(errno));
		return 1;
	}

	size_t header = sizeof("[Trash Info]\nPath=");
	lseek(fd,(long)header-1,SEEK_SET);

	char buffer[PATH_MAX];
	ssize_t biread = read(fd,buffer ,sizeof(buffer)-1);
	if ( biread  < 0 ) {
		fprintf(stderr,"restore->read: %s\n",strerror(errno));
		close(fd);
		return 1;
	}
	buffer[biread] = '\0';

	char ogPath[PATH_MAX];
	size_t o = 0;
	for(;(buffer[o] != '\n') && (buffer[o] != '\0') ;o++)
		ogPath[o] = buffer[o];
	ogPath[o] = '\0';

	if (renameat2(0,objTrashPath,0,ogPath,RENAME_NOREPLACE)) {
		fprintf(stderr,"restore->move: %s\n",strerror(errno));
		close(fd);
		return 1;
	}
	if (unlink(objmdPath) < 0) {
		fprintf(stderr,"restore->unlink: %s\n",strerror(errno));
		close(fd);
		return 1;
	}
	close(fd);
	printf("Sucessfully restored %s to %s\n",arg,ogPath);
	return 0;
}
