/* Functions of the game replaced outright. translate.py leaves these addresses out. */
#include "guest.h"
#include "runtime.h"

/* Finds the installed DirectX version through DirectX's own diagnostic library. Report 9.0c. */
void sub_00406930(Cpu *restrict c) {
    wr32(c, ARG(0), 9);
    wr32(c, ARG(1), 0);
    wr8(c, ARG(2), 'c');
    RET_C(0);
}
