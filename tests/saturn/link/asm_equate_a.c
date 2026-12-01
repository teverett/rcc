// EXPECT: 3
//
// An equate inside an asm block in a separately compiled object is a plain constant: linking
// that object at a nonzero offset must not relocate it like a label address.
int scaled(void);
int tableValue(void);
int main() {
    return (scaled() == 1200) + (tableValue() == 37) * 2;
}
