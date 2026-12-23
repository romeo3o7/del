#include <dirent.h>
#include <errno.h>
#include <string.h>
#include <unistd.h>
#include <stdio.h>

#include "include/structure.h"

// path max = 4096 - 1 for '/' - 1 for \0 = 4094 / 2 = 2047
// so im thinking max theortically is 2047 seprate objs
#define Capacity 4000

typedef struct {
	char *objects[Capacity];
	int top;
} Stack ;

static int isStackEmpty(Stack *stack)
{
	return stack->top == -1;
}

static void pop(Stack *stack)
{
	if (isStackEmpty(stack))
	{
		return;
	}
	stack->top--;
}

static int push(Stack *stack, char *val)
{
	if (stack->top >= Capacity - 1) return 1;
	stack->objects[++stack->top] = val;
	return 0;
}

static int toknizer(Stack *stack,char **paths,int abs)
{
	for (int i = abs ? 1 : 0; i < 2; i++)
	{
		for (char *tok = strtok(paths[i],"/"); tok; tok = strtok(NULL,"/"))
		{
			if (strcmp(tok,".")  == 0) continue;
			if (strcmp(tok,"..") == 0)
			{
				pop(stack);
				continue;
			}
			if (push(stack,tok)) return 1;
		}
	}
	return 0;
}

static int constructPath(Stack *stack, char *dest, size_t destsize)
{
	size_t offset = 0;
	if (stack->top == -1)
	{
		dest[0] = '/';
		dest[1] = '\0';
	}
	for (int i = 0; i <= stack->top; i++)
	{
		int bytesWritten = snprintf(dest + offset, destsize - offset, "/%s",stack->objects[i]);
		if (bytesWritten < 0 || (size_t)bytesWritten >= destsize - offset) return 1;
		offset += (size_t)bytesWritten;
	}
	return 0;
}

static int realpath_butBetter(const char *path, char *dest, size_t destsize)
{
	char cwd[PATH_MAX];
	char inPath[PATH_MAX];
	if (path[0] == '\0' || strlen(path) >= sizeof(inPath))
	{
		fprintf(stderr,"path's size can't be resolved\n");
		return 1;
	}
	if (strcpy(inPath, path) == NULL) return 1;
	if (getcwd(cwd,sizeof(cwd)) == NULL)
	{
		fprintf(stderr,"failed to get CWD\n");
		return 1;
	}
	char *paths[2] = {cwd,inPath};
	Stack stack = {0};
	stack.top = -1;
	int abs = inPath[0] == '/';
	if (toknizer(&stack,paths,abs)) return 1;
	if (constructPath(&stack,dest,destsize)) return 1;
	return 0;
}

static int istrashpath(const char *trash, const char *path)
{
	// refuse
	size_t trashlen = strlen(trash) - (sizeof("/files/") - sizeof((char)'\0'));
	return strncmp(trash,path,trashlen) == 0 &&
		(path[trashlen] == '\0' || path[trashlen] == '/');
}

static int ishomepath(const char *home, const char *path)
{
	// accept
	size_t homelen = strlen(home);
	return strncmp(home,path,homelen);
}

int processPath(const char *suppliedPath,SystemPaths *syspaths,ObjectAttr *obj )
{
	if (realpath_butBetter(suppliedPath, obj->objpath, sizeof(obj->objpath)))
	{
		printf("del: Failed to locate '%s': ",suppliedPath);
		return 1;
	}
	if (ishomepath(syspaths->homePath,obj->objpath)  ||
		istrashpath(syspaths->trashPath,obj->objpath) )
	{

		fprintf(stderr,"del: Operation not allowed\n");
		return 1;
	}
	if (mybaseName(obj->objname,sizeof(obj->objname),obj->objpath))
	{
		fprintf(stderr,"del: base name for '%s failed\n",suppliedPath);
		return 1;
	}
	return 0;
}
int rmobj(const char *obj)
{
	int objstat = objtype(obj);
	if ( objstat < 0 ) return 1;
	if (objstat)
	{
		if (deldir(obj)) return 1;
		if (rmdir(obj) == -1) {
			fprintf(stderr,"del: failed to remove dir %s: %s\n" , obj, strerror(errno));
			return 1;
		}
	}
	else
	{
		if ( unlink(obj) == -1)
		{
			fprintf(stderr,"del: unlinking failed: %s\n",strerror(errno));
			return 1;
		}
	}
	return 0;
}

int clrdir(const char *path)
{
	int status = 0;
	DIR *dir = opendir(path);
    if (!dir)
	{
		fprintf(stderr,"del: failed to open dir %s: %s\n" , path , strerror(errno));
		return 1;
	}
    struct dirent *ent;
	while ((ent = readdir(dir)) != NULL)
	{
		if(strcmp(ent->d_name,".") == 0 || strcmp(ent->d_name,"..") == 0) continue;
		char fullPath[PATH_MAX];
		int pathstat = snprintf(fullPath,sizeof(fullPath),"%s/%s" , path , ent->d_name);
		if (pathstat < 0 || (size_t)pathstat >= sizeof(fullPath))
		{
			closedir(dir);
			return 1;
		}
		int typestatus = objtype(fullPath);
		if (typestatus < 0)
		{
			closedir(dir);
			return 1;
		}
		if (typestatus == 1)
		{
			if (clrdir(fullPath) != 0)
			{
				status = 1;
				continue;
			}
			if (rmdir(fullPath) == -1)
			{
				fprintf(stderr,"del: remove dir '%s' failed: %s\n" , fullPath, strerror(errno));
				closedir(dir);
				return 1;
			}

		}
		else
		{
			if (unlink(fullPath) == -1)
			{
				fprintf(stderr,"del: remove file '%s' failed: %s\n" , fullPath, strerror(errno));
				closedir(dir);
				return 1;
			}
		}
	}

	closedir(dir);
	return status;
}

int mybaseName(char *dest, size_t destSize, const char *arg)
{
    size_t len = strlen(arg);
    if (len == 0) return 1;
    size_t right = len - 1;
	// start from the end, if '/' trim
    while (right > 0 && arg[right] == '/') right--;
	if (arg[right] == '/' && right == 0) return 1;

    size_t left = right;
	// start where right stopped, trim out '/' prefix
    while (left > 0 && arg[left - 1] != '/') left--;
	// how much to copy
    size_t delta = right - left + 1;
	if (delta >= destSize - sizeof(".100.trashinfo")) return 1;
    memcpy(dest, arg + left, delta);
    dest[delta] = '\0';
    return 0;
}

