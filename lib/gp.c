#include <ctype.h>
#include <stdio.h>
void usage(void);
int clrdir(const char *cd);
int conf(const char *prompt);

void usage(void) {
	char msg[] =
		"del [object] (to delete an object)\n"
		"del -- (to disable flags)\ndel [flag]\n"
		"Flags:\n"
		"\t-ls\t\tto View Trash content\n"
		"\t-clr\t\tto Clear Trash content\n"
		"\t-restore\tto restore an object (the object exact Trash name after the flag is needed)\n"
		"\t-fr\t\tto permanently remove an object (the object exact name after the flag is needed)\n";
	printf("%s",msg);
}

int conf(const char *prompt) {
	printf("%s - [y/n]: " , prompt);
	fflush(stdout);
	int in = tolower(getc(stdin));
	switch (in) {
		case 'y':
			return 0;
		case 'n':
			return 1;
		default:
			return -1;
	}
}
