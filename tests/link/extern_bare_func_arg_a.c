// EXPECT: 1
// A bare function name passed as a plain *value* (not called, and not an array-initializer
// element like extern_dispatch_a.c's own `table[2] = {fa, fb}`) across a real link boundary:
// 'callback'/'register_callback'/'run_callback' are only ever defined in
// extern_bare_func_arg_b.c. Regression for IRBuilder.cpp's ExprKind::Var case resolving a bare
// name it doesn't already know as a variable by auto-creating an external *data* placeholder
// (g_callback) even when an earlier `extern` prototype already says it's a function - --link
// used to fail with "undefined symbol 'g_callback'" against the real 'fn_callback'
// extern_bare_func_arg_b.c emits.
extern void callback(void);
extern void register_callback(void (*fn)(void));
extern int run_callback();

int main() {
    register_callback(callback);
    return run_callback();
}
