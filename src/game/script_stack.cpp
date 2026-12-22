// Prints the functions that a script is in.
#include <string.h>
extern "C" {
#include "../lua/luadebug.h"
}
#include "engine.h"
#include "diagnostic.h"
#include "script_stack.h"

void PrintScriptStack(lua_State *L, int first, int count) // 0x005caa10
{
    int level = first + 1;
    int last = level + count;
    DiagnosticSink *sink = GetDiagnosticSink();
    if (!sink)
        return;
    sink->Write("* Stack Trace");
    lua_Debug ar;
    while (lua_getstack(L, level, &ar)) {
        if (!lua_getinfo(L, "lnS", &ar)) {
            ScriptError("Error Getting lua stack info");
            return;
        }
        const char *file = ar.short_src;
        while (true) {
            file = strchr(file, '\\');
            if (!file) {
                file = ar.short_src;
                break;
            } else
                file++;
            if (!_strnicmp(file, "scripts\\", 8)) {
                file += 8;
                break;
            }
        }
        // OB-024 (docs/original-bugs.md): the quote is not closed
        sink->Printf("%d: %-25s (line %4d, file '%s) (%s)", level, ar.name, ar.currentline, file, ar.namewhat);
        level++;
        if (level == last)
            break;
    }
    if (level == 1)
        sink->Write("** No Stack Trace Available");
}
