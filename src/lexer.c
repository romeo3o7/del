#include <string.h>
#include <linux/limits.h>
#include <unistd.h>
#include <stdio.h>

#define Capacity 4000

typedef struct {
	char *objects[Capacity];
	int top;
} Stack ;

int isStackEmpty(Stack *stack)
{
	return stack->top == -1;
}
void pop(Stack *stack)
{
	if (isStackEmpty(stack)) {
		return;
	}
	stack->top--;
}

int push(Stack *stack, char *val)
{
	if (stack->top >= Capacity - 1) return 1;
	stack->objects[++stack->top] = val;
	return 0;
}
int toknizer(Stack *stack,char **paths,int abs)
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

int constructPath(Stack *stack, char *dest, size_t destsize)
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

int realpath_butBetter(char *path)
{
	char cwd[PATH_MAX];
	if (getcwd(cwd,sizeof(cwd)) == NULL) return 1;
	char *paths[2] = {cwd,path};
	Stack stack = {0};
	stack.top = -1;
	int abs = path[0] == '/';
	if (toknizer(&stack,paths,abs)) return 1;
	char finalpath[PATH_MAX];
	if (constructPath(&stack,finalpath,sizeof(finalpath))) return 1;
	return 0;
}

