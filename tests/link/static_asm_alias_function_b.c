// Same-named 'static' function as static_asm_alias_function_a.c's own
// `helper`, in a completely independent object - plain C only, no asm{}
// block, so no alias ever gets emitted for this one.
static int helper() {
    return 1;
}

int otherHelper() {
    return helper() - 1;  // 0
}
