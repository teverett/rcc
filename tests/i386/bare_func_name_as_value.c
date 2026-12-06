// EXPECT: 1
// Regression: a bare function name passed as a value (not called) - e.g. proc_create("x",
// helper) below - used to resolve as a reference to data (g_helper) instead of a function
// (fn_helper), even though 'helper' is already known to be a function (defined earlier in this
// same file). IRBuilder.cpp's ExprKind::Var case called resolveVar() unconditionally, which
// falls back to auto-creating an external *data* placeholder on any name that isn't already a
// local/global variable - never checking funcByName_ first the way an explicit '&name' already
// did. Confirmed via a two-file --format=coff + --link repro before the fix: --link failed with
// "undefined symbol 'g_helper'" against the real 'fn_helper' the defining file emitted.
int ran;

void helper(void) {
    ran = 1;
}

void proc_create(char *name, void (*fn)(void)) {
    ran = name[0];
    (fn)();
}

int main(void) {
    ran = 0;
    proc_create("x", helper);
    return ran;
}
