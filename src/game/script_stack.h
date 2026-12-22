// Prints the functions that a script is in.
#ifndef PSY_SCRIPT_STACK_H
#define PSY_SCRIPT_STACK_H

#include "luafunc.h"

// Leaves out the first functions. A count of 0 prints all of them.
void PrintScriptStack(lua_State *L, int first, int count);  // 0x005caa10, provisional name

#endif
