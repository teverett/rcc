// One byte per check (1 = pass) collected in order and written to RESULT.BIN
// in the directory the program started in.
unsigned char results[128];
int nresults;

void check(int ok) {
    results[nresults] = ok != 0;
    nresults = nresults + 1;
}

void finish() {
    int h;
    int i;
    h = dos_create("\\RESULT.BIN", 0);
    i = 0;
    while (i < nresults) {
        dos_buf_set(i, results[i]);
        i = i + 1;
    }
    dos_write(h, nresults);
    dos_close(h);
}

int streq(char *a, char *b) {
    int i;
    i = 0;
    while (a[i] != 0 && a[i] == b[i]) {
        i = i + 1;
    }
    return a[i] == b[i];
}
