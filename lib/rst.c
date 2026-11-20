#define _GNU_SOURCE
#include <fcntl.h>
#include <errno.h>
#include <dirent.h>
#include <string.h>
#include <unistd.h>
#include <stdio.h>
int concatStringsNoMalloc(char *dest, size_t destSize, const char *s1, const char *s2);
int rsobj(char *arg, char *trash, char* meta);

int rsobj(char *arg, char *trash, char* meta) {
	char Tpath[PATH_MAX];
	if (concatStringsNoMalloc(Tpath,sizeof(Tpath),trash,arg))
		return 1;

	char Mname[NAME_MAX];
	if(concatStringsNoMalloc(Mname,sizeof(Mname),arg,".trashinfo"))
		return 1;

	char Mpath[PATH_MAX];
	if (concatStringsNoMalloc(Mpath,sizeof(Mpath),meta,Mname))
		return 1;

	int fd = open(Mpath,O_RDONLY);
	if (fd < 0) {
		fprintf(stderr,"%s: %s\n","restore->open",strerror(errno));
		return 1;
	}

	size_t header = sizeof("[Trash Info]\nPath=");
	lseek(fd,(long)header-1,SEEK_SET);

	char buffer[PATH_MAX];
	ssize_t biread = read(fd,buffer ,sizeof(buffer)-1);
	if ( biread  < 0 ) {
		fprintf(stderr,"%s: %s\n","restore->read",strerror(errno));
		close(fd);
		return 1;
	}
	buffer[biread] = '\0';

	char ogPath[PATH_MAX];
	size_t o = 0;
	for(;(buffer[o] != '\n') && (buffer[o] != '\0') ;o++)
		ogPath[o] = buffer[o];
	ogPath[o] = '\0';

	if (renameat2(0,Tpath,0,ogPath,RENAME_NOREPLACE)) {
		fprintf(stderr,"%s: %s\n","restore->rename",strerror(errno));
		close(fd);
		return 1;
	}
	if ( unlink(Mpath) < 0) {
		fprintf(stderr,"%s: %s\n","restore->unlink",strerror(errno));
		close(fd);
		return 1;
	}
	close(fd);
	return 0;
}
