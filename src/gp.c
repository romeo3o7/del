#include <string.h>
#include <unistd.h>
#include <ctype.h>
#include <stdio.h>
#include <errno.h>

#include "include/gp.h"

void usage(void)
{
	char msg[] =
		"del [Flag] [objects]...\n\n"
		"  -P\t Permanently Remove an Object\n"
		"  -R\t Restore an Object\n"
		"  -C\t Clear All Trash Content\n"
		"  -ls\t View Trash Content\n";
	if (write(1,msg,sizeof(msg) - 1) == -1)
	{
		fprintf(stderr,"del: write failed: %s\n",strerror(errno));
	}
}

int conf(const char *prompt)
{
	printf("%s - [y/n]: " , prompt);
	int in = tolower(getc(stdin));
	int c;
	while ((c = getc(stdin)) != '\n' && c != EOF);
	switch (in)
	{
		case 'y':
			return 0;
		case 'n':
			return 1;
		default:
			return -1;
	}
}

int catStrings(char *dest, size_t destSize, const char *s1, const char *s2)
{
	if(destSize == 0) return 1;
	size_t s1Size = strlen(s1);
	size_t s2Size = strlen(s2);
	if (s1Size + s2Size + 1 > destSize )
	{
		fprintf(stderr,"del: concating strings failed, argument too large\n");
		return 1;
	}
	memcpy(dest,s1,s1Size);
	memcpy(dest + s1Size ,s2,s2Size);
	dest[s1Size + s2Size] = '\0';
	return 0;
}
