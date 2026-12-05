#ifndef GP_H
#define GP_H
#include <stddef.h>
void usage(void);
int viewDir(const char *cd);
int clrdir(const char *cd);
int isDir(const char *obj);
int conf(const char *prompt);
int catStrings(char *dest, size_t destSize, const char *s1, const char *s2);

#endif
