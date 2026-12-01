// EXPECT: 7
//
// An asm block in one object reads and writes elements of arrays defined in another through
// `label+offset` operands, so each relocation must keep its addend; the other object's
// uninitialized global must start at 0 even though that object has no main.
int arr[4] = {10, 20, 30, 40};
int copyThird(void);
extern int counter;
extern int dest[3];
int main() {
    int r = 0;
    if (copyThird() == 30) r |= 1;
    if (dest[1] == 30 && dest[0] == 0 && dest[2] == 0) r |= 2;
    if (counter == 0) r |= 4;
    return r;
}
