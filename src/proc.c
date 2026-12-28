#include <stdio.h>
#include <errno.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <errno.h>
#include <error.h>

#include "include/proc.h"

int task(char*path,  char *argument[])
{
    pid_t childProcess = fork();
	if (childProcess == 0)
	{
	    execvp(path, argument); // here child is gone if succesful
		error(0,errno,"child process failed");
	    exit(EXIT_FAILURE);
	} else if (childProcess == -1)
	{
		error(0,errno,"failed to fork");
	    return -1;
	}
	// parent
	int childProcessStatus;
	waitpid(childProcess, &childProcessStatus , 0); // wait for the child to run and read its exit status
	if (WIFEXITED(childProcessStatus)) // if the child exited normally
	{
	    return WEXITSTATUS(childProcessStatus); //return its status to be read in main
	}
	return -1;
}
