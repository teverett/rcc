extern int counter;

int bump(int by) {
    counter = counter + by;
    return counter;
}

int read_counter() { return counter; }
