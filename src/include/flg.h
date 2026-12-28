#ifndef FLG_H
#define FLG_H
#include "structure.h"

typedef enum
{
	SUCCESS_EXIT,
	FAILURE,
	SUCCESS_CONTINUE,
	DISABLE,
} FlagResult;

int flagHand(SystemPaths *syspaths, ObjectAttr *obj,int index , char **args);

#endif
