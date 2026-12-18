#include <string.h>
#include <stdio.h>

#define Capacity 255

typedef struct {
	char *objects[Capacity];
	int top;
} Stack ;

void pop(Stack *stack)
{
	if (stack->top == -1) return;
	stack->top--;
}

void push(Stack *stack, char *val)
{
	if (stack->top >= Capacity - 1) return;
	stack->objects[++stack->top] = val;
}

int parsePath(char *path)
{
	Stack stack = {0};
	size_t len = strlen(path);
	stack.top = -1;
	int abs = path[0] == '/';
	if (abs && len == 1) return 1;

	char *top = {0};
	for (char *tok = strtok(path,"/"); tok; tok = strtok(NULL,"/"))
	{
		push(&stack,tok);

		if (strcmp(tok,".") == 0)
		{
			pop(&stack);
		}

		if (strcmp(tok,"..") == 0 )
		{
			pop(&stack);
			int isStackEmpty = stack.top == -1;
			top = isStackEmpty ? "" : stack.objects[stack.top];
			int isprevdd = strcmp(top,"..") == 0;
			if (isprevdd || isStackEmpty)
			{
				if (!abs) push(&stack,tok);
				continue;
			}

			pop(&stack);
		}
	}

	return 0;
}
