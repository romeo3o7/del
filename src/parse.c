#include <string.h>
#include <stdio.h>

#define Capacity 255

typedef struct {
	char *tokens[Capacity];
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
	stack->tokens[++stack->top] = val;
}

int parsePath(char *path)
{
	Stack stack = {0};
	stack.top = -1;

	for (char *tok = strtok(path,"/"); tok; tok = strtok(NULL,"/"))
	{
		if (strcmp(tok,".") == 0) continue;
		if (strcmp(tok,"..") == 0) { pop(&stack); continue; }
		push(&stack,tok);
	}

	while (stack.top != -1)
	{
		printf("%s\n", stack.tokens[stack.top]);
		pop(&stack);
	}

	return 0;
}
