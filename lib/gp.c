#include <ctype.h>
#include <stdio.h>
void usage(void);
int clrdir(const char *cd);
int conf(const char *prompt);

void usage(void) {
	char msg[] =
		"del [object] (to delete an object)\n"
		"del -- (to disable flags)\ndel [flag]\n"
		"\t-ls\t\tto View Trash content\n"
		"\t-clr\t\tto Clear Trash content\n"
		"\t-fr\t\tto permanently remove an object\n"
		"\t-restore\tto restore an object (the object exact Trash name is needed)\n";
	printf("%s",msg);
}

int conf(const char *prompt) {
	printf("%s - [y/n]: " , prompt);
	int in = tolower(getc(stdin));
	int c;
	while ((c = getc(stdin)) != '\n' && c != EOF);
	switch (in) {
		case 'y':
			return 0;
		case 'n':
			return 1;
		default:
			return -1;
	}
}
