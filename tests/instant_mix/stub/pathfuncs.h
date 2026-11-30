/* firmware/common/pathfuncs.c's path_strip_volume(), for the paths the test
   gives (stubs.c) */
#ifndef _PATHFUNCS_H_
#define _PATHFUNCS_H_
#include <stdbool.h>
#include <limits.h>

#define ROOT_VOLUME INT_MAX

int path_strip_volume(const char *name, const char **nameptr, bool greedy);
#endif
