int counter;

void callback(void) {
    counter = 1;
}

void register_callback(void (*fn)(void)) {
    (fn)();
}

int run_callback() {
    return counter;
}
