#include <fcntl.h>
#include <errno.h>
#include <dirent.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <stdio.h>
int concatStringsNoMalloc(char *dest, size_t destSize, const char *s1, const char *s2);
int objectMetadata(const char *meta , const char *objectTrashName ,const char *objectPath);

int objectMetadata(const char *meta , const char *objectTrashName ,const char *objectPath) {
	char metadataPath[PATH_MAX];
	if (concatStringsNoMalloc(metadataPath, sizeof(metadataPath),meta,objectTrashName)) return 1;

	char file[PATH_MAX];
	if (concatStringsNoMalloc(file,sizeof(file) , metadataPath , ".trashinfo")) return 1;

	int fd = open(file, O_WRONLY | O_CREAT,0600);
	if (fd < 0) {
		fprintf(stderr,"file descriptor: %s\n", strerror(errno));
		return 1;
	}

	char *x = "[Trash Info]\nPath=";

	char data[PATH_MAX + NAME_MAX + 32];
	if (concatStringsNoMalloc(data,sizeof(data),x,objectPath)) {
		close(fd);
		return 1;
	}

	size_t dlen = strlen(data);
	data[dlen++] = '\n';
	data[dlen] = '\0';

	char deletionTime[32];
    time_t now = time(NULL);
    struct tm *tm = localtime(&now);

    if (!tm || strftime(deletionTime, sizeof(deletionTime),"%Y-%m-%dT%H:%M:%S\n", tm) == 0) {
        close(fd);
        return 1;
    }

	char *y = "DeletionDate=";

	if (concatStringsNoMalloc(data + dlen ,sizeof(data) - dlen ,y,deletionTime)) {
		close(fd);
		return 1;
	}

	if (write(fd, data , strlen(data)) < 0 ) {
		fprintf(stderr,"Writing to file: %s\n", strerror(errno));
		close(fd);
		return 1;
	}
	close(fd);
	return 0;
}

