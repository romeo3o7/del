#include <string.h>
#include <stdio.h>
int malname(char *name);
int baseName(char *dest, size_t destSize, char *arg);
int catStrings(char *dest, size_t destSize, const char *s1, const char *s2);

int malname(char *name) {
	size_t len = strlen(name);
    if (len == 0) return 1;
	_Bool isCdir = (name[0] == '.' && len == 1);
	_Bool isPdir = (name[0] == '.' && name[1] == '.' && len == 2);
	if(isCdir || isPdir) return 1;
	return 0;
}

int catStrings(char *dest, size_t destSize, const char *s1, const char *s2) {
	if(destSize == 0) return 1;
	size_t s1Size = strlen(s1);
	size_t s2Size = strlen(s2);
	if (s1Size + s2Size + 1 > destSize ) {
		fprintf(stderr,"concating strings :argument too large\n");
		return 1;
	}
	memcpy(dest,s1,s1Size);
	memcpy(dest + s1Size ,s2,s2Size);
	dest[s1Size + s2Size] = '\0';
	return 0;
}
int baseName(char *dest, size_t destSize, char *arg) {
    size_t len = strlen(arg);
    if (len == 0) return 1;
	if (len >= destSize) return 1;
    size_t right = len - 1;
	// start from the end, if '/' trim
    while (right > 0 && arg[right] == '/') right--;
	if (arg[right] == '/' && right == 0) return 1;

    size_t left = right;
	// start where right stopped, trim out '/' prefix
    while (left > 0 && arg[left - 1] != '/') left--;
	// how much to copy
    size_t delta = right - left + 1;

    memcpy(dest, arg + left, delta);
    dest[delta] = '\0';
    return 0;
}
