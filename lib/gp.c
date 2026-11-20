#include <stdio.h>
void usage(void);

void usage(void) {
	char msg[] =
		"del [object] (to delete an object)\n"
		"del -- (to disable flags)\ndel [flag]\n"
		"Flags:\n"
		"\t--ls\t\tto View Trash content\n"
		"\t--clr\t\tto Clear Trash content\n"
		"\t--restore\tto restore an object (the object exact Trash name after the flag is needed)\n"
		"\t--ls\t\tto permanently remove an object (the object exact name after the flag is needed)\n";
	printf("%s",msg);
}
