#include <string.h>
#include <stdio.h>
int rmobj(const char *obj);
int viewDir(const char *cd);
void usage(void);
int conf(const char *prompt);
int clrdir(const char *cd);
int rsobj(char *arg, char *trash, char* meta);
int flagHand(char *trash, char* meta, int index , char **args);

int flagHand(char *trash, char* meta, int index , char **args) {
	/* return 0 if main should take controle
	 * return 1 if its a flag and is handled, -1 flag fails or not found
	 * 2 to disable flags*/
	char *arg = args[index++];
	if ( arg[0] == '-' ) {
		size_t argLen = strlen(arg);
		if (argLen == 2 && arg[0] == '-' && arg[1] == '-') return 2;

		else if (strcmp("-fr",arg) == 0) {
			int confstatus = conf("Are You Sure? It Will be Removed Permanently [y/n]: ");
			if (confstatus != 0) return confstatus;

			if(!args[index]) {
				fprintf(stderr,"specify object to remove\n");
				return -1;
			}
			while (args[index]) {
				if (rmobj(args[index++])) return -1;
			}
			return 1;
		}

		else if (strcmp("-clr",arg) == 0 ) {
			char *dirs[] = {trash , meta};
			int confstatus = conf("Are You Sure? All Trash Content Will be Removed [y/n]: ");
			if (confstatus != 0) return confstatus;

			for (int i = 0; i < 2; i++ ) {
				char *cd = dirs[i];
				if(clrdir(cd)) return -1;
			}
			return 1;
		}

		else if (strcmp("-restore",arg) == 0 ) {
			if (!args[index]) {
				fprintf(stderr,"specify object to restore\n");
				return -1;
			}
			while(args[index]) {
				if (rsobj(args[index++],trash,meta)) return -1;
			}
			return 1;
		}

		else if (strcmp("-ls",arg) == 0 ) {
			if (viewDir(trash)) return -1;
			return 1;
		}

		else if (strcmp("-help",arg) == 0 || strcmp("-h",arg) == 0) {
			usage();
			return 1;
		}

		fprintf(stderr,"flag not found\ntry 'del -h' for more information\n");
		return -1;

	}
	return 0;
}
