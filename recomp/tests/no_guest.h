/* The tables translate.py writes, for tests that run without a translated program. */
#include "runtime.h"
#include "shims.h"

const u32 rc_entry = 0, rc_exe_crc = 0;
const RcFunction rc_functions[] = {{0, 0}};
const RcThunk rc_thunks[] = {{0, 0}};
const RcImport rc_imports[] = {{0, 0, 0}};
const RcModule rc_modules[] = {{0, 0, 0, 0}};

static int failures;
#define EXPECT(ok, ...) do { if (!(ok)) { failures++; printf("line %d: ", __LINE__); printf(__VA_ARGS__); putchar('\n'); } } while (0)
